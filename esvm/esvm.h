// esvm.h  ES I/O standard version 1 (IO.md) for es.h, on a desktop
//
// PORTS (the recommended layout):
//  0     query: out selects a port, in gives its device type (port 0: the version)
//  1     console: in next character or -1, out character                      type 1
//  2     debug number output                                                  type 2
//  3..6  screen 256x256: x, y, color (r, g, b), present                       type 3
//  7     keyboard: out selects a key, in reads it and selects the next        type 4
//  8, 9  random numbers: seed, value                                          type 5
//  10,11 timer: milliseconds, wait                                            type 6
//  12..14 storage: address high, address low, data                            type 7
//
// stb style: define ESVM_IMPLEMENTATION in one file before including it (ESVM_STATIC for static functions).
//   ESVM_init(storage file or NULL); ES_run(&pc, memory, memory_len, ESVM_input, ESVM_output) ...; ESVM_cleanup();
// Everything that differs between hosts is in the "platform" section; the rest is standard C.

#ifndef ESVM_H_
#define ESVM_H_

#include "../es.h"

#ifndef ESVM_DEF
#ifdef ESVM_STATIC
#define ESVM_DEF static inline
#else
#define ESVM_DEF extern
#endif
#endif

ESVM_DEF bool ESVM_init(char* storage_file_path);
ESVM_DEF void ESVM_cleanup(void);
ESVM_DEF ES_SWORD ESVM_input(ES_UWORD port);
ESVM_DEF void ESVM_output(ES_UWORD port, ES_SWORD data);

#define ESVM_VERSION 1

#define ESVM_SCREEN_WIDTH 256
#define ESVM_SCREEN_HEIGHT 256

#ifndef ESVM_STORAGE_MAX_WORDS
#define ESVM_STORAGE_MAX_WORDS (1u << 24)
#endif

typedef enum { ESVM_TYPE_CONSOLE = 1, ESVM_TYPE_DEBUG, ESVM_TYPE_SCREEN, ESVM_TYPE_KEYBOARD, ESVM_TYPE_RANDOM, ESVM_TYPE_TIMER, ESVM_TYPE_STORAGE } ESVM_DeviceType;

typedef enum {
    ESVM_PORT_QUERY = 0,
    ESVM_PORT_CONSOLE = 1,
    ESVM_PORT_DEBUG = 2,
    ESVM_PORT_SCREEN = 3,               // +0 x, +1 y, +2 color, +3 present
    ESVM_PORT_KEYBOARD = 7,
    ESVM_PORT_RANDOM = 8,               // +0 seed, +1 value
    ESVM_PORT_TIMER = 10,               // +0 timer, +1 wait
    ESVM_PORT_STORAGE = 12,             // +0 address high, +1 address low, +2 data
} ESVM_Port;

#ifdef ESVM_IMPLEMENTATION
#define PICOFB_IMPLEMENTATION
#endif
#include "picofb.h"

#ifdef ESVM_IMPLEMENTATION

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// ---------------------------------------------------------------- platform

#ifdef _WIN32
#include <windows.h>
#include <conio.h>

static uint64_t ESVM_time_ms(void) { return (uint64_t)GetTickCount64(); }
static void ESVM_sleep_ms(uint64_t ms) { Sleep((DWORD)ms); }
static void ESVM_console_open(void) {}
static void ESVM_console_close(void) {}
static int ESVM_console_poll(void) {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD type = GetFileType(h), n = 0;
    unsigned char c;
    if (type == FILE_TYPE_CHAR) return _kbhit() ? (unsigned char)_getch() : -1;
    if (type == FILE_TYPE_PIPE && (!PeekNamedPipe(h, NULL, 0, NULL, &n, NULL) || n == 0)) return -1;
    if (!ReadFile(h, &c, 1, &n, NULL) || n == 0) return -2;
    return c;
}

#else
#include <poll.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>

static uint64_t ESVM_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}
static void ESVM_sleep_ms(uint64_t ms) {
    struct timespec ts = {(time_t)(ms / 1000u), (long)(ms % 1000u) * 1000000L};
    nanosleep(&ts, NULL);
}

static bool ESVM_console_raw = false;
static struct termios ESVM_console_saved;
static void ESVM_console_close(void) {
    if (ESVM_console_raw) tcsetattr(0, TCSANOW, &ESVM_console_saved);
    ESVM_console_raw = false;
}
static void ESVM_console_signal(int sig) {
    ESVM_console_close();
    signal(sig, SIG_DFL);
    raise(sig);
}
static void ESVM_console_open(void) {
    static bool tried = false;
    if (tried) return;
    tried = true;
    if (!isatty(0) || tcgetattr(0, &ESVM_console_saved) != 0) return;
    struct termios t = ESVM_console_saved;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    if (tcsetattr(0, TCSANOW, &t) != 0) return;
    ESVM_console_raw = true;
    atexit(ESVM_console_close);
    signal(SIGINT, ESVM_console_signal);
    signal(SIGTERM, ESVM_console_signal);
    signal(SIGHUP, ESVM_console_signal);
    signal(SIGQUIT, ESVM_console_signal);
}
static int ESVM_console_poll(void) {
    struct pollfd p = {0, POLLIN, 0};
    unsigned char c;
    if (poll(&p, 1, 0) <= 0) return -1;
    if (read(0, &c, 1) != 1) return -2;
    return c;
}
#endif

// ---------------------------------------------------------------- devices

static ES_UWORD ESVM_query_port = 0;

static bool ESVM_console_eof = false;

static PICOFB_Window ESVM_window = {0};
static bool ESVM_window_open = false;
static ES_UWORD ESVM_screen_x = 0, ESVM_screen_y = 0;
static uint8_t ESVM_screen_channel = 0;
static uint8_t ESVM_screen_r = 0, ESVM_screen_g = 0;

static ES_UWORD ESVM_keyboard_key = 0;

static ES_UWORD ESVM_rng_mod = 0;
static uint32_t ESVM_rng_state = 1;

static uint64_t ESVM_timer_reference = 0;

static FILE* ESVM_storage_file = NULL;
static ES_UWORD* ESVM_storage = NULL;
static uint32_t ESVM_storage_size = 0, ESVM_storage_capacity = 0, ESVM_storage_address = 0;

static ES_SWORD ESVM_console_read(void) {
    fflush(stdout);
    if (ESVM_console_eof) return -1;
    ESVM_console_open();
    int c = ESVM_console_poll();
    if (c == -2) { ESVM_console_eof = true; return -1; }
    return (ES_SWORD)c;
}

static void ESVM_screen(void) {
    if (ESVM_window_open) return;
    if (!PICOFB_init("ESVM", ESVM_SCREEN_WIDTH, ESVM_SCREEN_HEIGHT, &ESVM_window)) { fprintf(stderr, "esvm: cannot open the window\n"); exit(1); }
    ESVM_window_open = true;
    PICOFB_update(&ESVM_window);
}

static uint32_t ESVM_rng_next(void) {                 // xorshift32
    ESVM_rng_state ^= ESVM_rng_state << 13;
    ESVM_rng_state ^= ESVM_rng_state >> 17;
    ESVM_rng_state ^= ESVM_rng_state << 5;
    return ESVM_rng_state;
}

static ES_SWORD ESVM_timer(void) {
    uint64_t elapsed = ESVM_time_ms() - ESVM_timer_reference;
    return (ES_SWORD)(elapsed > (uint64_t)ES_SWORD_MAX ? ES_SWORD_MAX : elapsed);
}

static void ESVM_wait(ES_SWORD until) {
    fflush(stdout);
    for (;;) {
        ES_SWORD now = ESVM_timer();
        if (now >= until || now == ES_SWORD_MAX) return;
        uint64_t left = (uint64_t)(until - now);
        if (ESVM_window_open) { ESVM_sleep_ms(left < 10 ? left : 10); PICOFB_update(&ESVM_window); } else ESVM_sleep_ms(left);
    }
}

static bool ESVM_storage_reserve(uint32_t words) { 
    if (words <= ESVM_storage_capacity) return true;
    uint32_t capacity = ESVM_storage_capacity ? ESVM_storage_capacity : 4096;
    while (capacity < words) capacity *= 2;
    if (capacity > ESVM_STORAGE_MAX_WORDS) capacity = ESVM_STORAGE_MAX_WORDS;
    ES_UWORD* grown = (ES_UWORD*)realloc(ESVM_storage, capacity * sizeof(ES_UWORD));
    if (!grown) return false;
    ESVM_storage = grown;
    ESVM_storage_capacity = capacity;
    return true;
}

static bool ESVM_storage_open(char* path) { 
    FILE* file = fopen(path, "r+b");
    if (!file) file = fopen(path, "w+b");
    if (!file) return false;
    uint8_t bytes[sizeof(ES_UWORD)];
    while (ESVM_storage_size < ESVM_STORAGE_MAX_WORDS && fread(bytes, 1, sizeof(bytes), file) == sizeof(bytes)) {
        if (!ESVM_storage_reserve(ESVM_storage_size + 1)) { fclose(file); return false; }
        ES_UWORD word = 0;
        for (size_t i = 0; i < sizeof(bytes); i++) word |= (ES_UWORD)((ES_UWORD)bytes[i] << (8 * i));
        ESVM_storage[ESVM_storage_size++] = word;
    }
    ESVM_storage_file = file;
    return true;
}

static void ESVM_storage_close(void) {
    if (ESVM_storage_file) fclose(ESVM_storage_file);
    ESVM_storage_file = NULL;
    free(ESVM_storage);
    ESVM_storage = NULL;
    ESVM_storage_size = ESVM_storage_capacity = ESVM_storage_address = 0;
}

static ES_SWORD ESVM_storage_read(void) {
    uint32_t address = ESVM_storage_address++;
    return address < ESVM_storage_size ? (ES_SWORD)ESVM_storage[address] : 0;
}

static void ESVM_storage_write(ES_UWORD word) { 
    uint32_t address = ESVM_storage_address++;
    if (address >= ESVM_STORAGE_MAX_WORDS || !ESVM_storage_reserve(address + 1)) return;
    while (ESVM_storage_size < address) ESVM_storage[ESVM_storage_size++] = 0;
    if (ESVM_storage_size == address) ESVM_storage_size++;
    ESVM_storage[address] = word;
    uint8_t bytes[sizeof(ES_UWORD)];
    for (size_t i = 0; i < sizeof(bytes); i++) bytes[i] = (uint8_t)(word >> (8 * i));
    if (fseek(ESVM_storage_file, (long)(address * sizeof(bytes)), SEEK_SET) == 0) {
        fwrite(bytes, 1, sizeof(bytes), ESVM_storage_file);
        fflush(ESVM_storage_file);
    }
}

// ---------------------------------------------------------------- interface

ESVM_DEF bool ESVM_init(char* storage_file_path) {
    ESVM_timer_reference = ESVM_time_ms();
    return storage_file_path == NULL || ESVM_storage_open(storage_file_path);
}

ESVM_DEF void ESVM_cleanup(void) {
    fflush(stdout);
    ESVM_console_close();
    ESVM_storage_close();
    if (ESVM_window_open) PICOFB_cleanup(&ESVM_window);
    ESVM_window_open = false;
}

ESVM_DEF ES_SWORD ESVM_input(ES_UWORD port) {
    switch (port) {
        case ESVM_PORT_QUERY:
            switch (ESVM_query_port) {
                case ESVM_PORT_QUERY:    return ESVM_VERSION;
                case ESVM_PORT_CONSOLE:  return ESVM_TYPE_CONSOLE;
                case ESVM_PORT_DEBUG:    return ESVM_TYPE_DEBUG;
                case ESVM_PORT_SCREEN:   return ESVM_TYPE_SCREEN;
                case ESVM_PORT_KEYBOARD: return ESVM_TYPE_KEYBOARD;
                case ESVM_PORT_RANDOM:   return ESVM_TYPE_RANDOM;
                case ESVM_PORT_TIMER:    return ESVM_TYPE_TIMER;
                case ESVM_PORT_STORAGE:  return ESVM_storage_file ? ESVM_TYPE_STORAGE : 0;
                default:                 return 0;
            }
        case ESVM_PORT_CONSOLE:
            return ESVM_console_read();
        case ESVM_PORT_SCREEN + 0:
            ESVM_screen();
            return ESVM_SCREEN_WIDTH;
        case ESVM_PORT_SCREEN + 1:
            ESVM_screen();
            return ESVM_SCREEN_HEIGHT;
        case ESVM_PORT_SCREEN + 3:
            ESVM_screen();
            PICOFB_update(&ESVM_window);
            return ESVM_window.quit ? 1 : 0;
        case ESVM_PORT_KEYBOARD: {
            ESVM_screen();
            ES_UWORD key = ESVM_keyboard_key++;
            return key < PICOFB_Key_COUNT ? (ES_SWORD)ESVM_window.input.keyboard[key] : 0;
        }
        case ESVM_PORT_RANDOM + 0:
            return (ES_SWORD)(ES_UWORD)((uint32_t)time(NULL) ^ (uint32_t)ESVM_time_ms());
        case ESVM_PORT_RANDOM + 1: {
            uint32_t r = ESVM_rng_next();
            return (ES_SWORD)(ES_UWORD)(ESVM_rng_mod == 0 ? r : r % ESVM_rng_mod);
        }
        case ESVM_PORT_TIMER:
            return ESVM_timer();
        case ESVM_PORT_STORAGE + 0:
            return ESVM_storage_file ? (ES_SWORD)(ES_UWORD)(ESVM_storage_size >> 16) : 0;
        case ESVM_PORT_STORAGE + 1:
            return ESVM_storage_file ? (ES_SWORD)(ES_UWORD)(ESVM_storage_size & 0xFFFFu) : 0;
        case ESVM_PORT_STORAGE + 2:
            return ESVM_storage_file ? ESVM_storage_read() : 0;
        default:
            return 0;
    }
}

ESVM_DEF void ESVM_output(ES_UWORD port, ES_SWORD data) {
    switch (port) {
        case ESVM_PORT_QUERY:
            ESVM_query_port = (ES_UWORD)data;
        break;
        case ESVM_PORT_CONSOLE:
            putchar((unsigned char)data);
        break;
        case ESVM_PORT_DEBUG:
            printf("%" ES_SWORD_FMT "\n", data);
        break;
        case ESVM_PORT_SCREEN + 0:
            ESVM_screen();
            ESVM_screen_x = (ES_UWORD)data;
            ESVM_screen_channel = 0;
        break;
        case ESVM_PORT_SCREEN + 1:
            ESVM_screen();
            ESVM_screen_y = (ES_UWORD)data;
            ESVM_screen_channel = 0;
        break;
        case ESVM_PORT_SCREEN + 2:
            ESVM_screen();
            switch (ESVM_screen_channel) {
                case 0: ESVM_screen_r = (uint8_t)data; ESVM_screen_channel = 1; break;
                case 1: ESVM_screen_g = (uint8_t)data; ESVM_screen_channel = 2; break;
                default:
                    if (ESVM_screen_x < ESVM_SCREEN_WIDTH && ESVM_screen_y < ESVM_SCREEN_HEIGHT && !ESVM_window.quit)
                        PICOFB_set_pixel(&ESVM_window, ESVM_screen_x, ESVM_screen_y,
                                         PICOFB_color_argb(0xFF, ESVM_screen_r, ESVM_screen_g, (uint8_t)data));
                    ESVM_screen_channel = 0;
                    if (++ESVM_screen_x >= ESVM_SCREEN_WIDTH) {
                        ESVM_screen_x = 0;
                        if (++ESVM_screen_y >= ESVM_SCREEN_HEIGHT) ESVM_screen_y = 0;
                    }
                break;
            }
        break;
        case ESVM_PORT_SCREEN + 3:
            ESVM_screen();
            ESVM_screen_channel = 0;
            if (!ESVM_window.quit) PICOFB_frame(&ESVM_window);
            PICOFB_update(&ESVM_window);
        break;
        case ESVM_PORT_KEYBOARD:
            ESVM_screen();
            ESVM_keyboard_key = (ES_UWORD)data;
            PICOFB_update(&ESVM_window);
        break;
        case ESVM_PORT_RANDOM + 0:
            ESVM_rng_state = (uint32_t)(ES_UWORD)data;
            if (ESVM_rng_state == 0) ESVM_rng_state = 1;
        break;
        case ESVM_PORT_RANDOM + 1:
            ESVM_rng_mod = (ES_UWORD)data;
        break;
        case ESVM_PORT_TIMER + 0:
            ESVM_timer_reference = ESVM_time_ms();
        break;
        case ESVM_PORT_TIMER + 1:
            ESVM_wait(data);
        break;
        case ESVM_PORT_STORAGE + 0:
            ESVM_storage_address = (ESVM_storage_address & 0xFFFFu) | (((uint32_t)(ES_UWORD)data & 0xFFFFu) << 16);
        break;
        case ESVM_PORT_STORAGE + 1:
            ESVM_storage_address = (ESVM_storage_address & 0xFFFF0000u) | ((uint32_t)(ES_UWORD)data & 0xFFFFu);
        break;
        case ESVM_PORT_STORAGE + 2:
            if (ESVM_storage_file) ESVM_storage_write((ES_UWORD)data);
        break;
        default: break;
    }
}

#endif // ESVM_IMPLEMENTATION

#endif // ESVM_H_
