#!/usr/bin/env python3
"""Load an ES program onto the board over its USB-UART and serve the program's I/O.

    eshost.py /dev/ttyUSB0 program.es [-b 115200] [-v]

The board has no devices of its own: every in/out of the program arrives here as a frame (see io.sv) and this
script implements the ES I/O standard version 1 (../../esvm/IO.md) with the same ports as esvm:

    port    device          in                                          out
    0       query           type of the selected port (port 0: 1)       select a port
    1       console         next byte of stdin, -1 if none              byte to stdout
    2       debug number    0                                           print the number and a newline
    3..6    screen 256x256  x: width, y: height, color: 0,              x, y, color (r, g, b), present
                            present: 1 if closed
    7       keyboard        state of the selected key, then the next    select a key
    8, 9    random numbers  seed source, value (mod 0: the whole word)  seed, mod
    10, 11  timer           milliseconds, 0                             reset, wait until

Words are 32 bit, the esasm default. The program must fit the board's RAM (65536 words).
The window opens at the first access to the screen or keyboard ports, so console programs need no display.
Exits when the program halts. Needs pyserial, and tkinter for the screen and keyboard.
"""

import argparse
import os
import struct
import sys
import threading
import time

OUT, IN, LOADED, HALT = 0, 1, 2, 3      # frame headers, board -> host

WORD_BITS = 32                          # must match WIDTH in ac701_top.sv
WORD_BYTES = WORD_BITS // 8
WORD = "<I"                             # one word, little endian
WORD_MASK = (1 << WORD_BITS) - 1
SWORD_MAX = WORD_MASK >> 1
RAM_WORDS = 65536                       # DEPTH in ac701_top.sv; the sentinel address is outside the RAM

def signed(x):
    x &= WORD_MASK
    return x - (1 << WORD_BITS) if x >> (WORD_BITS - 1) else x


VERSION = 1                             # of the I/O standard
TYPE_CONSOLE, TYPE_DEBUG, TYPE_SCREEN, TYPE_KEYBOARD, TYPE_RANDOM, TYPE_TIMER = 1, 2, 3, 4, 5, 6
P_QUERY, P_CONSOLE, P_DEBUG, P_SCREEN, P_KEYBOARD, P_RANDOM, P_TIMER = 0, 1, 2, 3, 7, 8, 10
DEVICES = {P_CONSOLE: TYPE_CONSOLE, P_DEBUG: TYPE_DEBUG, P_SCREEN: TYPE_SCREEN, P_KEYBOARD: TYPE_KEYBOARD,
           P_RANDOM: TYPE_RANDOM, P_TIMER: TYPE_TIMER}     # first port -> type, for the query


# key numbers written to the keyboard port, the values of PICOFB_Key in ../esvm/picofb.h
def _keymap():
    m = {}
    for i, ch in enumerate("abcdefghijklmnopqrstuvwxyz"):
        m[ch] = m[ch.upper()] = 1 + i
    for i in range(10):
        m[str(i)] = 27 + i
    for i in range(12):
        m["F%d" % (i + 1)] = 37 + i
    named = [
        ("Up", 49), ("Down", 50), ("Left", 51), ("Right", 52),
        ("Escape", 53), ("space", 54), ("Return", 55), ("KP_Enter", 55), ("Tab", 56), ("ISO_Left_Tab", 56),
        ("BackSpace", 57), ("Delete", 58), ("Insert", 59),
        ("Home", 60), ("End", 61), ("Prior", 62), ("Next", 63),
        ("Shift_L", 64), ("Shift_R", 65), ("Control_L", 66), ("Control_R", 67),
        ("Alt_L", 68), ("Alt_R", 69), ("Super_L", 70), ("Super_R", 71), ("Win_L", 70), ("Win_R", 71),
        ("minus", 72), ("equal", 73), ("bracketleft", 74), ("bracketright", 75), ("backslash", 76),
        ("semicolon", 77), ("apostrophe", 78), ("comma", 79), ("period", 80), ("slash", 81), ("grave", 82),
        ("Caps_Lock", 83),
        # the same keys with shift held (US layout): Tk reports the shifted symbol
        ("parenright", 27), ("exclam", 28), ("at", 29), ("numbersign", 30), ("dollar", 31),
        ("percent", 32), ("asciicircum", 33), ("ampersand", 34), ("asterisk", 35), ("parenleft", 36),
        ("underscore", 72), ("plus", 73), ("braceleft", 74), ("braceright", 75), ("bar", 76),
        ("colon", 77), ("quotedbl", 78), ("less", 79), ("greater", 80), ("question", 81), ("asciitilde", 82),
    ]
    m.update(named)
    return m

KEYS = _keymap()
KEY_COUNT = 84


class Screen:
    """A 256x256 window with the keyboard state, like esvm's. Events are only processed in update()."""

    W = H = 256

    def __init__(self):
        try:
            import tkinter
        except ImportError as e:
            raise IOError("the screen and keyboard need tkinter: %s" % e)
        try:
            self.root = tkinter.Tk()
        except tkinter.TclError as e:
            raise IOError("cannot open the window for the screen and keyboard: %s" % e)
        self.root.title("eshost")
        self.root.resizable(False, False)
        self.fb = bytearray(self.W * self.H * 3)
        self.header = b"P6 %d %d 255\n" % (self.W, self.H)
        self.photo = tkinter.PhotoImage(master=self.root, width=self.W, height=self.H)
        tkinter.Label(self.root, image=self.photo, borderwidth=0).pack()
        self.keys = [0] * KEY_COUNT
        self.held = {}                              # keycode -> key number, so a release matches its press
        self.closed = False
        self.root.protocol("WM_DELETE_WINDOW", self._close)
        self.root.bind("<KeyPress>", self._press)
        self.root.bind("<KeyRelease>", self._release)
        self.root.bind("<FocusOut>", self._unfocus)
        self.present()

    def _press(self, e):
        k = KEYS.get(e.keysym)
        if k:
            self.held[e.keycode] = k
            self.keys[k] = 1

    def _release(self, e):
        k = self.held.pop(e.keycode, None) or KEYS.get(e.keysym)
        if k:
            self.keys[k] = 0

    def _unfocus(self, e):
        self.held.clear()
        self.keys = [0] * KEY_COUNT

    def _close(self):
        self.closed = True
        self.root.destroy()

    def pixel(self, x, y, r, g, b):
        i = (y * self.W + x) * 3
        self.fb[i:i + 3] = bytes((r, g, b))

    def present(self):
        if not self.closed:
            self.photo.configure(data=self.header + bytes(self.fb), format="PPM")

    def update(self):
        if not self.closed:
            self.root.update()


class Console:
    """stdin without waiting: read() is the next byte, or -1 if none has arrived (or at the end of the input).
    From a terminal every key is read on its own as it is pressed, without echo and without waiting for enter
    (ctrl-c still stops eshost); the terminal is restored at the exit. Pipes and files are read as they are."""

    def __init__(self):
        self.eof = False
        self.tried = False
        self.saved = None                       # the terminal settings to restore

    def single_keys(self):
        self.tried = True
        if os.name == "nt" or not sys.stdin.isatty():
            return                              # Windows: msvcrt.getch already reads single keys without echo
        import atexit, signal, termios
        fd = sys.stdin.fileno()
        self.saved = termios.tcgetattr(fd)
        mode = termios.tcgetattr(fd)
        mode[3] &= ~(termios.ICANON | termios.ECHO)
        mode[6][termios.VMIN], mode[6][termios.VTIME] = 1, 0
        termios.tcsetattr(fd, termios.TCSANOW, mode)
        atexit.register(self.restore)
        signal.signal(signal.SIGTERM, lambda sig, frame: sys.exit(128 + sig))

    def restore(self):
        if self.saved is not None:
            import termios
            termios.tcsetattr(sys.stdin.fileno(), termios.TCSANOW, self.saved)
            self.saved = None

    def read(self):
        sys.stdout.flush()                      # a prompt shows before the program polls for the answer
        if self.eof:
            return -1
        if not self.tried:
            self.single_keys()
        if os.name == "nt":
            import msvcrt
            if not sys.stdin.isatty():
                b = sys.stdin.buffer.read(1)    # a pipe or a file: blocks only until the next byte
            elif msvcrt.kbhit():
                b = msvcrt.getch()
            else:
                return -1
        else:
            import select
            if not select.select([sys.stdin], [], [], 0)[0]:
                return -1
            b = os.read(sys.stdin.fileno(), 1)
        if not b:
            self.eof = True
            return -1
        return b[0]


class Devices:
    """What each I/O port does, the same as esvm (../../esvm/esvm.h).
    inp(port) returns the value of in(port), out(port, value) handles out(port, value); values are words."""

    def __init__(self, verbose=False):
        self.verbose = verbose
        self.query = 0                          # the selected port
        self.console = Console()
        self.screen = None                      # opened at the first use of the screen or keyboard
        self.x = self.y = 0
        self.rgb = []                           # channels written of the current pixel
        self.key = 0                            # the selected key
        self.rng_state = 1                      # xorshift32, as in esvm
        self.rng_mod = 0
        self.t0 = self._ms()

    @staticmethod
    def _ms():
        return int(time.monotonic() * 1000)

    def _screen(self):
        if self.screen is None:
            self.screen = Screen()
        return self.screen

    def _rng_next(self):
        x = self.rng_state
        x ^= (x << 13) & 0xFFFFFFFF
        x ^= x >> 17
        x ^= (x << 5) & 0xFFFFFFFF
        self.rng_state = x
        return x

    def _timer(self):
        return min(self._ms() - self.t0, SWORD_MAX)

    def _wait(self, until):
        sys.stdout.flush()
        while True:
            now = self._timer()
            if now >= until or now == SWORD_MAX:
                return
            left = (until - now) / 1000
            if self.screen is not None:         # keep the window responsive
                time.sleep(min(left, 0.01))
                self.screen.update()
            else:
                time.sleep(left)

    def idle(self):
        """The serial line is quiet: keep the window responsive."""
        if self.screen is not None:
            self.screen.update()

    def inp(self, port):
        if port == P_QUERY:
            return VERSION if self.query == P_QUERY else DEVICES.get(self.query, 0)
        if port == P_CONSOLE:
            return self.console.read()
        if port == P_SCREEN:
            return self._screen().W
        if port == P_SCREEN + 1:
            return self._screen().H
        if port == P_SCREEN + 3:                        # closed?
            s = self._screen()
            s.update()
            return 1 if s.closed else 0
        if port == P_KEYBOARD:                          # the selected key, then select the next one
            s = self._screen()
            k, self.key = self.key, (self.key + 1) & WORD_MASK
            return s.keys[k] if k < KEY_COUNT else 0
        if port == P_RANDOM:                            # entropy to seed from
            return (int(time.time()) ^ self._ms()) & WORD_MASK
        if port == P_RANDOM + 1:                        # random word, modulo mod unless mod is 0
            r = self._rng_next()
            return r % self.rng_mod if self.rng_mod else r
        if port == P_TIMER:                             # milliseconds since the reference
            return self._timer()
        if self.verbose and port not in (P_SCREEN + 2, P_TIMER + 1):
            print("in(%d): no device" % port, file=sys.stderr)
        return 0

    def out(self, port, value):
        value &= WORD_MASK
        if port == P_QUERY:
            self.query = value
        elif port == P_CONSOLE:
            sys.stdout.buffer.write(bytes((value & 0xFF,)))
            sys.stdout.flush()
        elif port == P_DEBUG:
            print(signed(value), flush=True)
        elif port == P_SCREEN:
            self._screen()
            self.x, self.rgb = value, []
        elif port == P_SCREEN + 1:
            self._screen()
            self.y, self.rgb = value, []
        elif port == P_SCREEN + 2:                      # r, g, then b draws and advances
            s = self._screen()
            self.rgb.append(value & 0xFF)
            if len(self.rgb) == 3:
                if self.x < s.W and self.y < s.H:
                    s.pixel(self.x, self.y, *self.rgb)
                self.rgb = []
                self.x += 1
                if self.x >= s.W:
                    self.x = 0
                    self.y += 1
                    if self.y >= s.H:
                        self.y = 0
        elif port == P_SCREEN + 3:                      # present, then process events
            s = self._screen()
            self.rgb = []
            s.present()
            s.update()
        elif port == P_KEYBOARD:                        # select, then process events
            self.key = value
            self._screen().update()
        elif port == P_RANDOM:
            self.rng_state = value or 1
        elif port == P_RANDOM + 1:
            self.rng_mod = value
        elif port == P_TIMER:
            self.t0 = self._ms()
        elif port == P_TIMER + 1:
            self._wait(signed(value))
        elif self.verbose:
            print("out(%d, %d): no device" % (port, signed(value)), file=sys.stderr)


class Reader:
    """Reads the serial port in the background, so the board's frames are taken off the line while a device is busy
    (a timer wait, a slow window). read(n) returns up to n bytes, waiting at most the port's timeout."""

    def __init__(self, ser):
        self.ser = ser
        self.buf = bytearray()
        self.cv = threading.Condition()
        self.error = None
        threading.Thread(target=self._run, daemon=True).start()

    def _run(self):
        try:
            while True:
                data = self.ser.read(max(1, self.ser.in_waiting))
                if data:
                    with self.cv:
                        self.buf += data
                        self.cv.notify()
        except Exception as e:                      # the port was closed or unplugged
            with self.cv:
                self.error = e
                self.cv.notify()

    def read(self, n):
        with self.cv:
            if not self.buf and self.error is None:
                self.cv.wait(self.ser.timeout)
            if not self.buf and self.error is not None:
                raise IOError("serial port: %s" % self.error)
            data = bytes(self.buf[:n])
            del self.buf[:n]
            return data

    def clear(self):
        with self.cv:
            self.buf.clear()


class Board:
    """The host side of io.sv on any object with read(n) / write(data) like pyserial."""

    def __init__(self, ser, devices, verbose=False):
        self.ser = ser
        self.rx = Reader(ser)
        self.dev = devices
        self.verbose = verbose

    def _read(self, n, what):
        data = b""
        deadline = time.time() + 2.0
        while len(data) < n:
            chunk = self.rx.read(n - len(data))
            if chunk:
                data += chunk
            elif time.time() > deadline:
                raise IOError("timeout while reading %s" % what)
        return data

    def load(self, image):
        """Reset the loader with a break, send the program, wait for the board to confirm it."""
        words = len(image) // WORD_BYTES
        try:
            self.ser.send_break(0.25)           # back to loading, whatever the board was doing
        except Exception:
            pass                                # adapter without break: press the board reset instead
        time.sleep(0.05)
        self.ser.reset_input_buffer()
        self.rx.clear()
        self.ser.write(image)
        self.ser.flush()
        # the board answers 02 nl nh about IDLE_CYCLES (100 ms) after the last byte
        deadline = time.time() + 5.0
        while True:
            h = self.rx.read(1)
            if h and h[0] == LOADED:
                break
            if time.time() > deadline:
                raise IOError("no answer from the board: wrong port or baud rate, or the board is not loading")
        (n,) = struct.unpack(WORD, self._read(WORD_BYTES, "the load answer"))
        if n != words:
            raise IOError("the board wrote %d words, the program has %d" % (n, words))
        return words

    def serve(self):
        """Handle frames until the program halts. Returns 0."""
        while True:
            h = self.rx.read(1)
            if not h:
                self.dev.idle()
                continue
            h = h[0]
            if h == OUT:
                port, value = struct.unpack(WORD + WORD[1:], self._read(2 * WORD_BYTES, "an OUT frame"))
                if self.verbose:
                    print("OUT %5d <- %6d" % (port, signed(value)), file=sys.stderr)
                self.dev.out(port, value)
            elif h == IN:
                (port,) = struct.unpack(WORD, self._read(WORD_BYTES, "an IN frame"))
                value = self.dev.inp(port) & WORD_MASK
                if self.verbose:
                    print("IN  %5d -> %6d" % (port, signed(value)), file=sys.stderr)
                self.ser.write(struct.pack(WORD, value))
            elif h == HALT:
                return 0
            else:
                print("unexpected byte 0x%02X from the board" % h, file=sys.stderr)


def check_image(image):
    """None if image can be loaded, else why not."""
    if len(image) == 0 or len(image) % WORD_BYTES:
        return "not a %d-bit ES binary (%d bytes)" % (WORD_BITS, len(image))
    if len(image) > WORD_BYTES * RAM_WORDS:
        return "too large (%d words, the RAM has %d)" % (len(image) // WORD_BYTES, RAM_WORDS)
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("port", help="serial port of the board, e.g. /dev/ttyUSB0")
    ap.add_argument("program", help="esasm output (.es), assembled for 32-bit words")
    ap.add_argument("-b", "--baud", type=int, default=115200, help="must match the board (default 115200)")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every I/O access to stderr")
    args = ap.parse_args()

    with open(args.program, "rb") as f:
        image = f.read()
    why = check_image(image)
    if why:
        sys.exit("%s: %s" % (args.program, why))

    import serial                                   # pyserial
    ser = serial.Serial(args.port, args.baud, bytesize=8, parity="N", stopbits=1, timeout=0.1)
    board = Board(ser, Devices(args.verbose), args.verbose)
    try:
        words = board.load(image)
        print("loaded %d words" % words, file=sys.stderr)
        return board.serve()
    except KeyboardInterrupt:
        return 130
    except IOError as e:
        print("error: %s" % e, file=sys.stderr)
        return 1
    finally:
        board.dev.console.restore()
        ser.close()


if __name__ == "__main__":
    sys.exit(main())
