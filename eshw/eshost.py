#!/usr/bin/env python3
"""Load an ES program onto the board over its USB-UART and serve the program's I/O.

    eshost.py /dev/ttyUSB0 program.es [-b 115200] [-v]

The board has no devices of its own: every in/out of the program arrives here as a frame
(see io.sv) and this script implements the same ports as esvm (see ../esvm/README.md):

    port  in                                          out
    0     present the frame, returns 0                pixel: five writes x y r g b
    1     state of the selected key (0 up, 1 down),   select a key
          2 when the window was closed
    2     a word that changes between runs           seed the random number generator (0 counts as 1)
    3     random word 0..mod-1                        write new mod
    4     milliseconds since the reference,           set the reference to now
          stops at 32767
    31    -                                           debug console output number
    32    -                                           debug console output character

The program must be assembled for 16-bit words (esasm built with -DES_WORD_SIZE=16) and be at most
65535 words: address 65535 is the sentinel.
The 256x256 window opens at the first access to port 0 or 1, so console programs need no display.
Exits when the program halts. Needs pyserial, and tkinter for the screen and keyboard.
"""

import argparse
import struct
import sys
import time

OUT, IN, LOADED, HALT = 0, 1, 2, 3      # frame headers, board -> host

WORD_MASK = 0xFFFF
SWORD_MAX = 0x7FFF
MAX_WORDS = 0xFFFF                      # the last address is the sentinel

def s16(x):
    x &= WORD_MASK
    return x - 0x10000 if x & 0x8000 else x


# key numbers written to port 1, the values of PICOFB_Key in ../esvm/picofb.h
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
            raise IOError("the screen and keyboard (ports 0 and 1) need tkinter: %s" % e)
        try:
            self.root = tkinter.Tk()
        except tkinter.TclError as e:
            raise IOError("cannot open the window for ports 0 and 1: %s" % e)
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


class Devices:
    """What each I/O port does, the same as esvm.
    inp(port) returns the value of in(port), out(port, value) handles out(port, value); values are 16 bit."""

    def __init__(self, verbose=False):
        self.verbose = verbose
        self.screen = None                      # opened at the first use of port 0 or 1
        self.pix = []                           # port 0: the words of the pixel being written
        self.key = 0                            # port 1: the selected key
        self.rng_state = 1                      # port 2: xorshift32, as in esvm
        self.rng_mod = 1                        # port 3
        self.t0 = self._ms()                    # port 4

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

    def idle(self):
        """The serial line is quiet: keep the window responsive."""
        if self.screen is not None:
            self.screen.update()

    def inp(self, port):
        if port == 0:                                   # present, then process events
            s = self._screen()
            s.present()
            s.update()
            self.pix = []
            return 0
        if port == 1:                                   # process events, then the selected key
            s = self._screen()
            s.update()
            if s.closed:
                return 2
            return s.keys[self.key] if self.key < KEY_COUNT else 0
        if port == 2:                                   # entropy to seed from
            return (int(time.time()) ^ self._ms()) & WORD_MASK
        if port == 3:                                   # random 0..mod-1
            return self._rng_next() % self.rng_mod if self.rng_mod else 0
        if port == 4:                                   # milliseconds since the reference
            return min(self._ms() - self.t0, SWORD_MAX)
        if self.verbose:
            print("in(%d): no device" % port, file=sys.stderr)
        return 0

    def out(self, port, value):
        value &= WORD_MASK
        if port == 0:                                   # x y r g b, each truncated to 8 bits
            self.pix.append(value & 0xFF)
            if len(self.pix) == 5:
                self._screen().pixel(*self.pix)
                self.pix = []
        elif port == 1:
            self.key = value
        elif port == 2:
            self.rng_state = value or 1
        elif port == 3:
            self.rng_mod = value
        elif port == 4:
            self.t0 = self._ms()
        elif port == 31:                                # debug: a number
            print(s16(value), flush=True)
        elif port == 32:                                # debug: a character
            sys.stdout.write(chr(value & 0xFF))
            sys.stdout.flush()
        elif self.verbose:
            print("out(%d, %d): no device" % (port, s16(value)), file=sys.stderr)


class Board:
    """The host side of io.sv on any object with read(n) / write(data) like pyserial."""

    def __init__(self, ser, devices, verbose=False):
        self.ser = ser
        self.dev = devices
        self.verbose = verbose

    def _read(self, n, what):
        data = b""
        deadline = time.time() + 2.0
        while len(data) < n:
            chunk = self.ser.read(n - len(data))
            if chunk:
                data += chunk
            elif time.time() > deadline:
                raise IOError("timeout while reading %s" % what)
        return data

    def load(self, image):
        """Reset the loader with a break, send the program, wait for the board to confirm it."""
        words = len(image) // 2
        try:
            self.ser.send_break(0.25)           # back to loading, whatever the board was doing
        except Exception:
            pass                                # adapter without break: press the board reset instead
        time.sleep(0.05)
        self.ser.reset_input_buffer()
        self.ser.write(image)
        self.ser.flush()
        # the board answers 02 nl nh about IDLE_CYCLES (100 ms) after the last byte
        deadline = time.time() + 5.0
        while True:
            h = self.ser.read(1)
            if h and h[0] == LOADED:
                break
            if time.time() > deadline:
                raise IOError("no answer from the board: wrong port or baud rate, or the board is not loading")
        n = struct.unpack("<H", self._read(2, "the load answer"))[0]
        if n != words:
            raise IOError("the board wrote %d words, the program has %d" % (n, words))
        return words

    def serve(self):
        """Handle frames until the program halts. Returns 0."""
        while True:
            h = self.ser.read(1)
            if not h:
                self.dev.idle()
                continue
            h = h[0]
            if h == OUT:
                port, value = struct.unpack("<HH", self._read(4, "an OUT frame"))
                if self.verbose:
                    print("OUT %5d <- %6d" % (port, s16(value)), file=sys.stderr)
                self.dev.out(port, value)
            elif h == IN:
                (port,) = struct.unpack("<H", self._read(2, "an IN frame"))
                value = self.dev.inp(port) & WORD_MASK
                if self.verbose:
                    print("IN  %5d -> %6d" % (port, s16(value)), file=sys.stderr)
                self.ser.write(struct.pack("<H", value))
            elif h == HALT:
                return 0
            else:
                print("unexpected byte 0x%02X from the board" % h, file=sys.stderr)


def check_image(image):
    """None if image can be loaded, else why not."""
    if len(image) == 0 or len(image) % 2:
        return "not a 16-bit ES binary (%d bytes)" % len(image)
    if len(image) > 2 * MAX_WORDS:
        return "too large (%d words, at most %d: address %d is the sentinel)" % (len(image) // 2, MAX_WORDS, MAX_WORDS)
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("port", help="serial port of the board, e.g. /dev/ttyUSB0")
    ap.add_argument("program", help="esasm output (.es), assembled for 16-bit words")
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
        ser.close()


if __name__ == "__main__":
    sys.exit(main())
