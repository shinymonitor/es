/*
           __                       ______   __            __
          |  \                     /      \ |  \          |  \
  ______   \$$  _______   ______  |  $$$$$$\| $$____      | $$____
 /      \ |  \ /       \ /      \ | $$_  \$$| $$    \     | $$    \
|  $$$$$$\| $$|  $$$$$$$|  $$$$$$\| $$ \    | $$$$$$$\    | $$$$$$$\
| $$  | $$| $$| $$      | $$  | $$| $$$$    | $$  | $$    | $$  | $$
| $$__/ $$| $$| $$_____ | $$__/ $$| $$      | $$__/ $$ __ | $$  | $$
| $$    $$| $$ \$$     \ \$$    $$| $$      | $$    $$|  \| $$  | $$
| $$$$$$$  \$$  \$$$$$$$  \$$$$$$  \$$       \$$$$$$$  \$$ \$$   \$$
| $$
| $$
 \$$

*/
// A minimal single-header cross-platform windowing library for displaying a framebuffer on screen with multi input and mouse handling
//================================================================================================================================
// DOCS
//================================================================================================================================
// Usage
// - PICOFB_init() a PICOFB_Window, then until PICOFB_Window.quit: draw into frame_buffer, PICOFB_frame(), PICOFB_update()
// - PICOFB_update() must run every iteration: compositors ping and OS event queues are bounded
// - Pixels are 0xAARRGGBB, alpha is ignored
//
// Backend selection (default: X11 on Linux, WIN32 on Windows, SDL3 elsewhere)
// - PICOFB_WAYLAND / PICOFB_FBDEV: pick that Linux backend
// - PICOFB_BACKEND_OVERRIDE + PICOFB_<X11/WAYLAND/FBDEV/WIN32/SDL>_BACKEND: force a backend
// - PICOFB_CUSTOM_BACKEND: no built-in backend. Typedef PICOFB_Backend (with uint16_t width, height) before including,
//   implement the API after including with PICOFB_IMPLEMENTATION. PICOFB_update() starts with PICOFB__begin_events()
//   and reports through PICOFB__key / __button / __mouse_pos / __mouse_rel / __scroll / __release_all
//
// Config (define before including)
// - PICOFB_MALLOC(size), PICOFB_FREE(ptr): allocator, define both or neither
// - PICOFB_DEF:               API linkage (default: static inline)
// - PICOFB_X11_NO_SHM:        X11 without MIT-SHM
// - PICOFB_WAYLAND_OLD_MEMFD: memfd_create through syscall() (glibc < 2.27)
// - PICOFB_FBDEV_DEVICE:      framebuffer device (default "/dev/fb0")
// - PICOFB_DOUBLE_BUFFER:     X11 (MIT-SHM) and Wayland flip between two buffers so PICOFB_frame() does not wait
//                             for the server to finish reading. frame_buffer then changes after every PICOFB_frame()
//                             and holds the frame before last. No effect on the other backends
//
// Build
// - X11:     -lX11 -lXext (no -lXext with PICOFB_X11_NO_SHM)
// - Wayland: -lwayland-client, xdg-shell-client-protocol.h and xdg-shell-protocol.c from wayland-scanner.
//            Include picofb.h before any system header, or build with -D_GNU_SOURCE
// - FBDEV:   access to the device and /dev/input/event* (video and input groups)
// - WIN32:   -lgdi32 -luser32
// - SDL:     -lSDL3
//
// API
// - bool        PICOFB_init(const char* title, uint16_t width, uint16_t height, PICOFB_Window* window)
// - void        PICOFB_frame(PICOFB_Window* window)                      present frame_buffer
// - void        PICOFB_update(PICOFB_Window* window)                     process OS events into input and quit
// - void        PICOFB_control(PICOFB_Window* window, PICOFB_Control c)  apply every setting (none are stored)
// - PICOFB_Info PICOFB_info(void)                                        screen size, needs no window and no cleanup
// - void        PICOFB_cleanup(PICOFB_Window* window)
//
// PICOFB_Window
// - uint32_t* frame_buffer: width * height pixels, owned by picofb. Re-read it after PICOFB_frame()
// - PICOFB_Input input:     state after the last PICOFB_update()
// - bool quit:              set when the window is closed
//
// PICOFB_Mouse
// - x, y:         position in framebuffer pixels, clamped. With mouse_capture: motion during the last PICOFB_update()
// - scroll_delta: wheel steps during the last PICOFB_update(), positive = away from the user
//
// PICOFB_Control
// - mouse_capture: relative motion, cursor confined and hidden
// - mouse_hide:    cursor hidden over the window
// - fullscreen:    framebuffer shown 1:1, centered on black (FBDEV always is)
//
// PICOFB_Info
// - max_x, max_y: screen size, {0, 0} on failure

//================================================================================================================================
// PICOFB
//================================================================================================================================

#ifndef PICOFB_H_
#define PICOFB_H_

#define PICOFB_VERSION "2.0.0"

//================================================================================================================================
// BACKEND SELECT
//================================================================================================================================

#if defined(PICOFB_CUSTOM_BACKEND) && !defined(PICOFB_BACKEND_OVERRIDE)
    #define PICOFB_BACKEND_OVERRIDE
#endif

#ifndef PICOFB_BACKEND_OVERRIDE
#ifdef __linux__
    #if defined(PICOFB_WAYLAND)
        #define PICOFB_WAYLAND_BACKEND
    #elif defined(PICOFB_FBDEV)
        #define PICOFB_FBDEV_BACKEND
    #else
        #define PICOFB_X11_BACKEND
    #endif
#elif defined(_WIN32)
    #define PICOFB_WIN32_BACKEND
#else
    #define PICOFB_SDL_BACKEND
#endif
#endif

#if defined(PICOFB_WAYLAND_BACKEND) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#if defined(PICOFB_FBDEV_BACKEND) && !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE
#endif

#if defined(PICOFB_MALLOC) != defined(PICOFB_FREE)
#error "picofb: define both PICOFB_MALLOC and PICOFB_FREE, or neither"
#endif
#ifndef PICOFB_MALLOC
#define PICOFB_MALLOC(size) malloc(size)
#define PICOFB_FREE(ptr) free(ptr)
#endif

#ifdef PICOFB_DOUBLE_BUFFER
#define PICOFB_BUFFER_COUNT 2
#else
#define PICOFB_BUFFER_COUNT 1
#endif

//================================================================================================================================
// BACKEND
//================================================================================================================================

#include <stdint.h>
#include <stdbool.h>

#ifdef PICOFB_X11_BACKEND
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/XKBlib.h>
#ifndef PICOFB_X11_NO_SHM
#include <sys/ipc.h>
#include <sys/shm.h>
#include <X11/extensions/XShm.h>
#endif
typedef struct {
    Display* display;
    XImage* image;
    GC gc;
    Window window;
    Window canvas;
    Atom wm_delete_window;
    #ifndef PICOFB_X11_NO_SHM
    XShmSegmentInfo shminfo;
    int32_t shm_completion;
    uint8_t shm_pending, shm_current;
    #endif
    uint16_t width, height;
    bool capture, grabbed;
} PICOFB_Backend;
#endif

#ifdef PICOFB_WAYLAND_BACKEND
#include <errno.h>
#include <poll.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <wayland-client.h>
#include "xdg-shell-client-protocol.h"
#ifdef PICOFB_WAYLAND_OLD_MEMFD
    #include <linux/memfd.h>
    #include <sys/syscall.h>
#endif
typedef struct {
    struct wl_display* display;
    #ifdef PICOFB_DOUBLE_BUFFER
    struct wl_event_queue* queue;
    #endif
    struct wl_surface* surface;
    struct xdg_wm_base* xdg_wm_base;
    struct xdg_surface* xdg_surface;
    struct xdg_toplevel* xdg_toplevel;
    struct wl_seat* seat;
    struct wl_keyboard* keyboard;
    struct wl_pointer* pointer;
    struct wl_buffer* buffers[PICOFB_BUFFER_COUNT];
    uint32_t enter_serial;
    int32_t last_x, last_y;
    uint16_t width, height;
    #ifdef PICOFB_DOUBLE_BUFFER
    uint8_t current;
    bool busy[PICOFB_BUFFER_COUNT];
    #endif
    bool capture, hide_cursor;
} PICOFB_Backend;
#endif

#ifdef PICOFB_FBDEV_BACKEND
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <linux/input.h>
#ifndef PICOFB_FBDEV_DEVICE
#define PICOFB_FBDEV_DEVICE "/dev/fb0"
#endif
#define PICOFB_FBDEV_MAX_DEVICES 16
typedef struct {
    uint8_t* fb_mem;
    uint8_t* origin;
    size_t fb_size;
    uint32_t stride, screen_width, screen_height;
    int32_t input_fd_count;
    int32_t input_fds[PICOFB_FBDEV_MAX_DEVICES];
    struct termios saved_termios;
    uint16_t width, height;
    bool termios_saved, capture, hide_cursor;
} PICOFB_Backend;
#endif

#ifdef PICOFB_WIN32_BACKEND
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
typedef struct {
    HWND hwnd;
    HDC hdc;
    HDC hdc_mem;
    HBITMAP hbitmap;
    int32_t wheel_acc;
    uint16_t width, height;
    bool capture;
} PICOFB_Backend;
#endif

#ifdef PICOFB_SDL_BACKEND
#include <SDL3/SDL.h>
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Texture* texture;
    float rel_x, rel_y, wheel_acc;
    uint16_t width, height;
} PICOFB_Backend;
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//================================================================================================================================
// PUBLIC API
//================================================================================================================================

typedef enum {
    PICOFB_Key_UNKNOWN = 0,
    // Letters
    PICOFB_Key_a, PICOFB_Key_b, PICOFB_Key_c, PICOFB_Key_d,
    PICOFB_Key_e, PICOFB_Key_f, PICOFB_Key_g, PICOFB_Key_h,
    PICOFB_Key_i, PICOFB_Key_j, PICOFB_Key_k, PICOFB_Key_l,
    PICOFB_Key_m, PICOFB_Key_n, PICOFB_Key_o, PICOFB_Key_p,
    PICOFB_Key_q, PICOFB_Key_r, PICOFB_Key_s, PICOFB_Key_t,
    PICOFB_Key_u, PICOFB_Key_v, PICOFB_Key_w, PICOFB_Key_x,
    PICOFB_Key_y, PICOFB_Key_z,
    // Numbers
    PICOFB_Key_0, PICOFB_Key_1, PICOFB_Key_2, PICOFB_Key_3,
    PICOFB_Key_4, PICOFB_Key_5, PICOFB_Key_6, PICOFB_Key_7,
    PICOFB_Key_8, PICOFB_Key_9,
    // Function keys
    PICOFB_Key_F1, PICOFB_Key_F2, PICOFB_Key_F3, PICOFB_Key_F4,
    PICOFB_Key_F5, PICOFB_Key_F6, PICOFB_Key_F7, PICOFB_Key_F8,
    PICOFB_Key_F9, PICOFB_Key_F10, PICOFB_Key_F11, PICOFB_Key_F12,
    // Arrow keys
    PICOFB_Key_UP, PICOFB_Key_DOWN, PICOFB_Key_LEFT, PICOFB_Key_RIGHT,
    // Control keys
    PICOFB_Key_ESC, PICOFB_Key_SPACE,
    PICOFB_Key_ENTER, PICOFB_Key_TAB, PICOFB_Key_BACKSPACE, PICOFB_Key_DELETE,
    PICOFB_Key_INSERT, PICOFB_Key_HOME, PICOFB_Key_END, PICOFB_Key_PAGEUP, PICOFB_Key_PAGEDOWN,
    // Modifiers
    PICOFB_Key_LSHIFT, PICOFB_Key_RSHIFT,
    PICOFB_Key_LCTRL, PICOFB_Key_RCTRL,
    PICOFB_Key_LALT, PICOFB_Key_RALT,
    PICOFB_Key_LSUPER, PICOFB_Key_RSUPER,
    // Punctuation/Symbols
    PICOFB_Key_MINUS, PICOFB_Key_EQUALS,
    PICOFB_Key_LBRACKET, PICOFB_Key_RBRACKET, PICOFB_Key_BACKSLASH,
    PICOFB_Key_SEMICOLON, PICOFB_Key_APOSTROPHE,
    PICOFB_Key_COMMA, PICOFB_Key_PERIOD, PICOFB_Key_SLASH, PICOFB_Key_GRAVE,
    // Lock keys
    PICOFB_Key_CAPSLOCK,
    PICOFB_Key_COUNT
} PICOFB_Key;

typedef struct {
    int16_t x, y;
    int8_t scroll_delta;
    bool left, middle, right;
} PICOFB_Mouse;

typedef struct {
    PICOFB_Mouse mouse;
    bool keyboard[PICOFB_Key_COUNT];
} PICOFB_Input;

typedef struct {
    uint16_t max_x, max_y;
} PICOFB_Info;

typedef struct {
    bool mouse_capture, mouse_hide, fullscreen;
} PICOFB_Control;

typedef struct {
    uint32_t* frame_buffer;
    PICOFB_Backend backend;
    PICOFB_Input input;
    bool quit;
} PICOFB_Window;

#ifndef PICOFB_DEF
#define PICOFB_DEF static inline
#endif

PICOFB_DEF bool PICOFB_init(const char* window_title, uint16_t width, uint16_t height, PICOFB_Window* picofb_window);
PICOFB_DEF void PICOFB_frame(PICOFB_Window* picofb_window);
PICOFB_DEF void PICOFB_update(PICOFB_Window* picofb_window);
PICOFB_DEF void PICOFB_control(PICOFB_Window* picofb_window, PICOFB_Control control);
PICOFB_DEF PICOFB_Info PICOFB_info(void);
PICOFB_DEF void PICOFB_cleanup(PICOFB_Window* picofb_window);

//================================================================================================================================
// BACKEND IMPLEMENTATIONS
//================================================================================================================================

#ifdef PICOFB_IMPLEMENTATION

//================================================================================================================================
// SHARED
//================================================================================================================================

static inline int32_t PICOFB__clamp(int32_t v, int32_t lo, int32_t hi) {return v < lo ? lo : v > hi ? hi : v;}
static inline int8_t PICOFB__clamps8(int32_t v) {return (int8_t)PICOFB__clamp(v, INT8_MIN, INT8_MAX);}
static inline int16_t PICOFB__clamps16(int32_t v) {return (int16_t)PICOFB__clamp(v, INT16_MIN, INT16_MAX);}
static inline uint16_t PICOFB__clampu16(int32_t v) {return (uint16_t)PICOFB__clamp(v, 0, UINT16_MAX);}

static inline void PICOFB__begin_events(PICOFB_Window* picofb_window, bool capture) {
    picofb_window->input.mouse.scroll_delta = 0;
    if (capture) picofb_window->input.mouse.x = picofb_window->input.mouse.y = 0;
}
static inline void PICOFB__key(PICOFB_Window* picofb_window, PICOFB_Key key, bool down) {
    if (key != PICOFB_Key_UNKNOWN) picofb_window->input.keyboard[key] = down;
}
static inline void PICOFB__button(PICOFB_Window* picofb_window, uint8_t button, bool down) {
    PICOFB_Mouse* m = &picofb_window->input.mouse;
    switch (button) {
        case 0: m->left = down; break;
        case 1: m->middle = down; break;
        case 2: m->right = down; break;
    }
}
static inline void PICOFB__mouse_pos(PICOFB_Window* picofb_window, int32_t x, int32_t y) {
    picofb_window->input.mouse.x = (int16_t)PICOFB__clamp(x, 0, picofb_window->backend.width - 1);
    picofb_window->input.mouse.y = (int16_t)PICOFB__clamp(y, 0, picofb_window->backend.height - 1);
}
static inline void PICOFB__mouse_rel(PICOFB_Window* picofb_window, int32_t dx, int32_t dy) {
    PICOFB_Mouse* m = &picofb_window->input.mouse;
    m->x = PICOFB__clamps16(m->x + dx);
    m->y = PICOFB__clamps16(m->y + dy);
}
static inline void PICOFB__scroll(PICOFB_Window* picofb_window, int32_t steps) {
    picofb_window->input.mouse.scroll_delta = PICOFB__clamps8(picofb_window->input.mouse.scroll_delta + steps);
}
static inline void PICOFB__release_all(PICOFB_Window* picofb_window) {
    PICOFB_Input* in = &picofb_window->input;
    memset(in->keyboard, 0, sizeof(in->keyboard));
    in->mouse.left = in->mouse.middle = in->mouse.right = false;
}


//================================================================================================================================

#ifdef PICOFB_X11_BACKEND

static inline PICOFB_Key PICOFB_X11_itt(KeySym key){
    switch(key) {
        case XK_a: return PICOFB_Key_a;
        case XK_b: return PICOFB_Key_b;
        case XK_c: return PICOFB_Key_c;
        case XK_d: return PICOFB_Key_d;
        case XK_e: return PICOFB_Key_e;
        case XK_f: return PICOFB_Key_f;
        case XK_g: return PICOFB_Key_g;
        case XK_h: return PICOFB_Key_h;
        case XK_i: return PICOFB_Key_i;
        case XK_j: return PICOFB_Key_j;
        case XK_k: return PICOFB_Key_k;
        case XK_l: return PICOFB_Key_l;
        case XK_m: return PICOFB_Key_m;
        case XK_n: return PICOFB_Key_n;
        case XK_o: return PICOFB_Key_o;
        case XK_p: return PICOFB_Key_p;
        case XK_q: return PICOFB_Key_q;
        case XK_r: return PICOFB_Key_r;
        case XK_s: return PICOFB_Key_s;
        case XK_t: return PICOFB_Key_t;
        case XK_u: return PICOFB_Key_u;
        case XK_v: return PICOFB_Key_v;
        case XK_w: return PICOFB_Key_w;
        case XK_x: return PICOFB_Key_x;
        case XK_y: return PICOFB_Key_y;
        case XK_z: return PICOFB_Key_z;
        case XK_0: return PICOFB_Key_0;
        case XK_1: return PICOFB_Key_1;
        case XK_2: return PICOFB_Key_2;
        case XK_3: return PICOFB_Key_3;
        case XK_4: return PICOFB_Key_4;
        case XK_5: return PICOFB_Key_5;
        case XK_6: return PICOFB_Key_6;
        case XK_7: return PICOFB_Key_7;
        case XK_8: return PICOFB_Key_8;
        case XK_9: return PICOFB_Key_9;
        case XK_F1: return PICOFB_Key_F1;
        case XK_F2: return PICOFB_Key_F2;
        case XK_F3: return PICOFB_Key_F3;
        case XK_F4: return PICOFB_Key_F4;
        case XK_F5: return PICOFB_Key_F5;
        case XK_F6: return PICOFB_Key_F6;
        case XK_F7: return PICOFB_Key_F7;
        case XK_F8: return PICOFB_Key_F8;
        case XK_F9: return PICOFB_Key_F9;
        case XK_F10: return PICOFB_Key_F10;
        case XK_F11: return PICOFB_Key_F11;
        case XK_F12: return PICOFB_Key_F12;
        case XK_Up: return PICOFB_Key_UP;
        case XK_Down: return PICOFB_Key_DOWN;
        case XK_Left: return PICOFB_Key_LEFT;
        case XK_Right: return PICOFB_Key_RIGHT;
        case XK_Escape: return PICOFB_Key_ESC;
        case XK_space: return PICOFB_Key_SPACE;
        case XK_Return: return PICOFB_Key_ENTER;
        case XK_Tab: return PICOFB_Key_TAB;
        case XK_BackSpace: return PICOFB_Key_BACKSPACE;
        case XK_Delete: return PICOFB_Key_DELETE;
        case XK_Insert: return PICOFB_Key_INSERT;
        case XK_Home: return PICOFB_Key_HOME;
        case XK_End: return PICOFB_Key_END;
        case XK_Page_Up: return PICOFB_Key_PAGEUP;
        case XK_Page_Down: return PICOFB_Key_PAGEDOWN;
        case XK_Shift_L: return PICOFB_Key_LSHIFT;
        case XK_Shift_R: return PICOFB_Key_RSHIFT;
        case XK_Control_L: return PICOFB_Key_LCTRL;
        case XK_Control_R: return PICOFB_Key_RCTRL;
        case XK_Alt_L: return PICOFB_Key_LALT;
        case XK_Alt_R: return PICOFB_Key_RALT;
        case XK_Super_L: return PICOFB_Key_LSUPER;
        case XK_Super_R: return PICOFB_Key_RSUPER;
        case XK_minus: return PICOFB_Key_MINUS;
        case XK_equal: return PICOFB_Key_EQUALS;
        case XK_bracketleft: return PICOFB_Key_LBRACKET;
        case XK_bracketright: return PICOFB_Key_RBRACKET;
        case XK_backslash: return PICOFB_Key_BACKSLASH;
        case XK_semicolon: return PICOFB_Key_SEMICOLON;
        case XK_apostrophe: return PICOFB_Key_APOSTROPHE;
        case XK_comma: return PICOFB_Key_COMMA;
        case XK_period: return PICOFB_Key_PERIOD;
        case XK_slash: return PICOFB_Key_SLASH;
        case XK_grave: return PICOFB_Key_GRAVE;
        case XK_Caps_Lock: return PICOFB_Key_CAPSLOCK;
        default: return PICOFB_Key_UNKNOWN;
    }
}


#ifndef PICOFB_X11_NO_SHM
#define PICOFB_X11_SHM_ON(b) ((b)->shminfo.shmaddr != NULL)

static Bool PICOFB_X11_shm_pred(Display* d, XEvent* ev, XPointer arg) {(void)d; return ev->type == *(int32_t*)arg;}
static int PICOFB_X11_ignore_error(Display* d, XErrorEvent* e) {(void)d; (void)e; return 0;}

static void PICOFB_X11_try_shm(PICOFB_Window* picofb_window, Visual* visual, int32_t depth) {
    PICOFB_Backend* b = &picofb_window->backend;
    b->image = XShmCreateImage(b->display, visual, (uint32_t)depth, ZPixmap, NULL, &b->shminfo, b->width, b->height);
    if (!b->image) return;
    b->shminfo.shmid = shmget(IPC_PRIVATE, (size_t)b->image->bytes_per_line * b->image->height * PICOFB_BUFFER_COUNT, IPC_CREAT | 0600);
    if (b->shminfo.shmid < 0) goto fail;
    b->shminfo.shmaddr = b->image->data = (char*)shmat(b->shminfo.shmid, NULL, 0);
    if (b->shminfo.shmaddr == (char*)-1) {shmctl(b->shminfo.shmid, IPC_RMID, NULL); goto fail;}
    b->shminfo.readOnly = False;
    XSync(b->display, False);
    int (*old_handler)(Display*, XErrorEvent*) = XSetErrorHandler(PICOFB_X11_ignore_error);
    XShmAttach(b->display, &b->shminfo);
    XSync(b->display, False);
    XSetErrorHandler(old_handler);
    struct shmid_ds ds;
    bool attached = shmctl(b->shminfo.shmid, IPC_STAT, &ds) == 0 && ds.shm_nattch >= 2;
    shmctl(b->shminfo.shmid, IPC_RMID, NULL);
    if (!attached) {shmdt(b->shminfo.shmaddr); goto fail;}
    picofb_window->frame_buffer = (uint32_t*)b->shminfo.shmaddr;
    b->shm_completion = XShmGetEventBase(b->display) + ShmCompletion;
    return;
fail:
    b->shminfo.shmaddr = NULL;
    b->image->data = NULL;
    XDestroyImage(b->image);
    b->image = NULL;
}
#else
#define PICOFB_X11_SHM_ON(b) false
#endif

static void PICOFB_X11_size_hints(PICOFB_Backend* b, bool fixed) {
    XSizeHints hints = {0};
    if (fixed) {
        hints.flags = PMinSize | PMaxSize;
        hints.min_width = hints.max_width = b->width;
        hints.min_height = hints.max_height = b->height;
    }
    XSetWMNormalHints(b->display, b->window, &hints);
}

static void PICOFB_X11_grab(PICOFB_Backend* b) {
    b->grabbed = XGrabPointer(b->display, b->canvas, True, ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync, GrabModeAsync, b->canvas, None, CurrentTime) == GrabSuccess;
    if (b->grabbed) XWarpPointer(b->display, None, b->canvas, 0, 0, 0, 0, b->width / 2, b->height / 2);
}

PICOFB_DEF bool PICOFB_init(const char* window_title, uint16_t width, uint16_t height, PICOFB_Window* picofb_window) {
    if (!picofb_window) return false;
    memset(picofb_window, 0, sizeof(PICOFB_Window));
    if (!width || !height) return false;
    PICOFB_Backend* b = &picofb_window->backend;
    b->width = width; b->height = height;
    b->display = XOpenDisplay(NULL);
    if (!b->display) {PICOFB_cleanup(picofb_window); return false;}
    int32_t screen = DefaultScreen(b->display);
    b->window = XCreateSimpleWindow(b->display, RootWindow(b->display, screen), 0, 0, width, height, 0, 0, BlackPixel(b->display, screen));
    b->canvas = XCreateSimpleWindow(b->display, b->window, 0, 0, width, height, 0, 0, BlackPixel(b->display, screen));
    XSetWindowBackgroundPixmap(b->display, b->canvas, None);
    XWindowAttributes wa;
    if (!XGetWindowAttributes(b->display, b->canvas, &wa)) {PICOFB_cleanup(picofb_window); return false;}
    if ((wa.depth != 24 && wa.depth != 32) || wa.visual->red_mask != 0xFF0000 || wa.visual->green_mask != 0xFF00 || wa.visual->blue_mask != 0xFF) {PICOFB_cleanup(picofb_window); return false;}
    b->gc = XCreateGC(b->display, b->canvas, 0, NULL);
    if (!b->gc) {PICOFB_cleanup(picofb_window); return false;}
    #ifndef PICOFB_X11_NO_SHM
    if (XShmQueryExtension(b->display)) PICOFB_X11_try_shm(picofb_window, wa.visual, wa.depth);
    #endif
    if (!PICOFB_X11_SHM_ON(b)) {
        size_t bytes = (size_t)width * height * sizeof(uint32_t);
        picofb_window->frame_buffer = (uint32_t*)PICOFB_MALLOC(bytes);
        if (!picofb_window->frame_buffer) {PICOFB_cleanup(picofb_window); return false;}
        memset(picofb_window->frame_buffer, 0, bytes);
        b->image = XCreateImage(b->display, wa.visual, (uint32_t)wa.depth, ZPixmap, 0, (char*)picofb_window->frame_buffer, width, height, 32, width * (int32_t)sizeof(uint32_t));
        if (!b->image) {PICOFB_cleanup(picofb_window); return false;}
    }
    if (b->image->bits_per_pixel != 32 || b->image->bytes_per_line != width * (int32_t)sizeof(uint32_t)) {PICOFB_cleanup(picofb_window); return false;}
    b->wm_delete_window = XInternAtom(b->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(b->display, b->window, &b->wm_delete_window, 1);
    XSelectInput(b->display, b->window, KeyPressMask | KeyReleaseMask | FocusChangeMask | StructureNotifyMask);
    XSelectInput(b->display, b->canvas, ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
    XStoreName(b->display, b->window, window_title ? window_title : "");
    PICOFB_X11_size_hints(b, true);
    XMapWindow(b->display, b->canvas);
    XMapWindow(b->display, b->window);
    XkbSetDetectableAutoRepeat(b->display, True, NULL);
    XFlush(b->display);
    return true;
}

PICOFB_DEF void PICOFB_frame(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    #ifndef PICOFB_X11_NO_SHM
    if (PICOFB_X11_SHM_ON(b)) {
        b->image->data = (char*)picofb_window->frame_buffer;
        XShmPutImage(b->display, b->canvas, b->gc, b->image, 0, 0, 0, 0, b->width, b->height, True);
        if (++b->shm_pending < PICOFB_BUFFER_COUNT) XFlush(b->display);
        else {
            XEvent ev;
            XIfEvent(b->display, &ev, PICOFB_X11_shm_pred, (XPointer)&b->shm_completion);
            b->shm_pending--;
        }
        #ifdef PICOFB_DOUBLE_BUFFER
        b->shm_current ^= 1;
        picofb_window->frame_buffer = (uint32_t*)b->shminfo.shmaddr + (size_t)b->shm_current * b->width * b->height;
        #endif
        return;
    }
    #endif
    XPutImage(b->display, b->canvas, b->gc, b->image, 0, 0, 0, 0, b->width, b->height);
    XFlush(b->display);
}

PICOFB_DEF void PICOFB_update(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    PICOFB__begin_events(picofb_window, b->capture);
    bool moved = false;
    int32_t px = 0, py = 0;
    XEvent ev;
    while (XPending(b->display) > 0) {
        XNextEvent(b->display, &ev);
        #ifndef PICOFB_X11_NO_SHM
        if (ev.type == b->shm_completion && PICOFB_X11_SHM_ON(b)) {
            if (b->shm_pending) b->shm_pending--;
            continue;
        }
        #endif
        switch (ev.type) {
            case KeyPress:
            case KeyRelease:
                PICOFB__key(picofb_window, PICOFB_X11_itt(XLookupKeysym(&ev.xkey, 0)), ev.type == KeyPress);
                break;
            case FocusIn:
                if (b->capture && !b->grabbed) PICOFB_X11_grab(b);
                break;
            case FocusOut:
                PICOFB__release_all(picofb_window);
                if (b->grabbed) {XUngrabPointer(b->display, CurrentTime); b->grabbed = false;}
                break;
            case ConfigureNotify:
                XMoveWindow(b->display, b->canvas, (ev.xconfigure.width - b->width) / 2, (ev.xconfigure.height - b->height) / 2);
                break;
            case ButtonPress:
            case ButtonRelease: {
                uint32_t button = ev.xbutton.button;
                if (button <= Button3) PICOFB__button(picofb_window, (uint8_t)(button - Button1), ev.type == ButtonPress);
                else if (ev.type == ButtonPress && button == Button4) PICOFB__scroll(picofb_window, 1);
                else if (ev.type == ButtonPress && button == Button5) PICOFB__scroll(picofb_window, -1);
                break;
            }
            case MotionNotify:
                px = ev.xmotion.x; py = ev.xmotion.y; moved = true;
                if (!b->capture) PICOFB__mouse_pos(picofb_window, px, py);
                break;
            case ClientMessage:
                if (ev.xclient.message_type == XInternAtom(b->display, "WM_PROTOCOLS", False) && (Atom)ev.xclient.data.l[0] == b->wm_delete_window) picofb_window->quit = true;
                break;
        }
    }
    int32_t cx = b->width / 2, cy = b->height / 2;
    if (b->grabbed && moved && (px != cx || py != cy)) {
        PICOFB__mouse_rel(picofb_window, px - cx, py - cy);
        XWarpPointer(b->display, None, b->canvas, 0, 0, 0, 0, cx, cy);
    }
    XFlush(b->display);
}

PICOFB_DEF void PICOFB_control(PICOFB_Window* picofb_window, PICOFB_Control control) {
    PICOFB_Backend* b = &picofb_window->backend;
    if (control.mouse_hide || control.mouse_capture) {
        char bits[1] = {0};
        Pixmap blank = XCreateBitmapFromData(b->display, b->window, bits, 1, 1);
        XColor black = {0};
        Cursor cursor = XCreatePixmapCursor(b->display, blank, blank, &black, &black, 0, 0);
        XDefineCursor(b->display, b->window, cursor);
        XFreeCursor(b->display, cursor);
        XFreePixmap(b->display, blank);
    }
    else XUndefineCursor(b->display, b->window);

    b->capture = control.mouse_capture;
    if (control.mouse_capture) {
        picofb_window->input.mouse.x = picofb_window->input.mouse.y = 0;
        Window focus;
        int32_t revert;
        XGetInputFocus(b->display, &focus, &revert);
        if (focus == b->window || focus == b->canvas || focus == PointerRoot) PICOFB_X11_grab(b);
    }
    else {
        if (b->grabbed) {XUngrabPointer(b->display, CurrentTime); b->grabbed = false;}
        Window root, child;
        int32_t rx, ry, x, y;
        uint32_t mask;
        if (XQueryPointer(b->display, b->canvas, &root, &child, &rx, &ry, &x, &y, &mask)) PICOFB__mouse_pos(picofb_window, x, y);
    }

    if (control.fullscreen) PICOFB_X11_size_hints(b, false);
    XEvent ev = {0};
    ev.xclient.type = ClientMessage;
    ev.xclient.window = b->window;
    ev.xclient.message_type = XInternAtom(b->display, "_NET_WM_STATE", False);
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = control.fullscreen;
    ev.xclient.data.l[1] = (long)XInternAtom(b->display, "_NET_WM_STATE_FULLSCREEN", False);
    ev.xclient.data.l[3] = 1;
    XSendEvent(b->display, DefaultRootWindow(b->display), False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    if (!control.fullscreen) PICOFB_X11_size_hints(b, true);
    XFlush(b->display);
}

PICOFB_DEF PICOFB_Info PICOFB_info(void) {
    PICOFB_Info info = {0, 0};
    Display* display = XOpenDisplay(NULL);
    if (!display) return info;
    info.max_x = PICOFB__clampu16(DisplayWidth(display, DefaultScreen(display)));
    info.max_y = PICOFB__clampu16(DisplayHeight(display, DefaultScreen(display)));
    XCloseDisplay(display);
    return info;
}

PICOFB_DEF void PICOFB_cleanup(PICOFB_Window* picofb_window) {
    if (!picofb_window || !picofb_window->backend.width) return;
    PICOFB_Backend* b = &picofb_window->backend;
    bool shm = PICOFB_X11_SHM_ON(b);
    if (b->display) {
        #ifndef PICOFB_X11_NO_SHM
        if (shm) {XShmDetach(b->display, &b->shminfo); XSync(b->display, False);}
        #endif
        if (b->image) {b->image->data = NULL; XDestroyImage(b->image);}
        #ifndef PICOFB_X11_NO_SHM
        if (shm) shmdt(b->shminfo.shmaddr);
        #endif
        if (b->gc) XFreeGC(b->display, b->gc);
        if (b->window) XDestroyWindow(b->display, b->window);
        XCloseDisplay(b->display);
    }
    if (picofb_window->frame_buffer && !shm) PICOFB_FREE(picofb_window->frame_buffer);
    memset(picofb_window, 0, sizeof(PICOFB_Window));
}

#endif // PICOFB_X11_BACKEND

//================================================================================================================================

#ifdef PICOFB_WAYLAND_BACKEND

static inline PICOFB_Key PICOFB_WAYLAND_itt(uint32_t keycode) {
    switch(keycode) {
        case KEY_A: return PICOFB_Key_a;
        case KEY_B: return PICOFB_Key_b;
        case KEY_C: return PICOFB_Key_c;
        case KEY_D: return PICOFB_Key_d;
        case KEY_E: return PICOFB_Key_e;
        case KEY_F: return PICOFB_Key_f;
        case KEY_G: return PICOFB_Key_g;
        case KEY_H: return PICOFB_Key_h;
        case KEY_I: return PICOFB_Key_i;
        case KEY_J: return PICOFB_Key_j;
        case KEY_K: return PICOFB_Key_k;
        case KEY_L: return PICOFB_Key_l;
        case KEY_M: return PICOFB_Key_m;
        case KEY_N: return PICOFB_Key_n;
        case KEY_O: return PICOFB_Key_o;
        case KEY_P: return PICOFB_Key_p;
        case KEY_Q: return PICOFB_Key_q;
        case KEY_R: return PICOFB_Key_r;
        case KEY_S: return PICOFB_Key_s;
        case KEY_T: return PICOFB_Key_t;
        case KEY_U: return PICOFB_Key_u;
        case KEY_V: return PICOFB_Key_v;
        case KEY_W: return PICOFB_Key_w;
        case KEY_X: return PICOFB_Key_x;
        case KEY_Y: return PICOFB_Key_y;
        case KEY_Z: return PICOFB_Key_z;
        case KEY_0: return PICOFB_Key_0;
        case KEY_1: return PICOFB_Key_1;
        case KEY_2: return PICOFB_Key_2;
        case KEY_3: return PICOFB_Key_3;
        case KEY_4: return PICOFB_Key_4;
        case KEY_5: return PICOFB_Key_5;
        case KEY_6: return PICOFB_Key_6;
        case KEY_7: return PICOFB_Key_7;
        case KEY_8: return PICOFB_Key_8;
        case KEY_9: return PICOFB_Key_9;
        case KEY_F1: return PICOFB_Key_F1;
        case KEY_F2: return PICOFB_Key_F2;
        case KEY_F3: return PICOFB_Key_F3;
        case KEY_F4: return PICOFB_Key_F4;
        case KEY_F5: return PICOFB_Key_F5;
        case KEY_F6: return PICOFB_Key_F6;
        case KEY_F7: return PICOFB_Key_F7;
        case KEY_F8: return PICOFB_Key_F8;
        case KEY_F9: return PICOFB_Key_F9;
        case KEY_F10: return PICOFB_Key_F10;
        case KEY_F11: return PICOFB_Key_F11;
        case KEY_F12: return PICOFB_Key_F12;
        case KEY_UP: return PICOFB_Key_UP;
        case KEY_DOWN: return PICOFB_Key_DOWN;
        case KEY_LEFT: return PICOFB_Key_LEFT;
        case KEY_RIGHT: return PICOFB_Key_RIGHT;
        case KEY_ESC: return PICOFB_Key_ESC;
        case KEY_SPACE: return PICOFB_Key_SPACE;
        case KEY_ENTER: return PICOFB_Key_ENTER;
        case KEY_TAB: return PICOFB_Key_TAB;
        case KEY_BACKSPACE: return PICOFB_Key_BACKSPACE;
        case KEY_DELETE: return PICOFB_Key_DELETE;
        case KEY_INSERT: return PICOFB_Key_INSERT;
        case KEY_HOME: return PICOFB_Key_HOME;
        case KEY_END: return PICOFB_Key_END;
        case KEY_PAGEUP: return PICOFB_Key_PAGEUP;
        case KEY_PAGEDOWN: return PICOFB_Key_PAGEDOWN;
        case KEY_LEFTSHIFT: return PICOFB_Key_LSHIFT;
        case KEY_RIGHTSHIFT: return PICOFB_Key_RSHIFT;
        case KEY_LEFTCTRL: return PICOFB_Key_LCTRL;
        case KEY_RIGHTCTRL: return PICOFB_Key_RCTRL;
        case KEY_LEFTALT: return PICOFB_Key_LALT;
        case KEY_RIGHTALT: return PICOFB_Key_RALT;
        case KEY_LEFTMETA: return PICOFB_Key_LSUPER;
        case KEY_RIGHTMETA: return PICOFB_Key_RSUPER;
        case KEY_MINUS: return PICOFB_Key_MINUS;
        case KEY_EQUAL: return PICOFB_Key_EQUALS;
        case KEY_LEFTBRACE: return PICOFB_Key_LBRACKET;
        case KEY_RIGHTBRACE: return PICOFB_Key_RBRACKET;
        case KEY_BACKSLASH: return PICOFB_Key_BACKSLASH;
        case KEY_SEMICOLON: return PICOFB_Key_SEMICOLON;
        case KEY_APOSTROPHE: return PICOFB_Key_APOSTROPHE;
        case KEY_COMMA: return PICOFB_Key_COMMA;
        case KEY_DOT: return PICOFB_Key_PERIOD;
        case KEY_SLASH: return PICOFB_Key_SLASH;
        case KEY_GRAVE: return PICOFB_Key_GRAVE;
        case KEY_CAPSLOCK: return PICOFB_Key_CAPSLOCK;
        default: return PICOFB_Key_UNKNOWN;
    }
}

static void PICOFB_WAYLAND_kb_key(void* d, struct wl_keyboard* k, uint32_t serial, uint32_t t, uint32_t key, uint32_t state) {
    (void)k; (void)serial; (void)t;
    PICOFB__key((PICOFB_Window*)d, PICOFB_WAYLAND_itt(key), state == WL_KEYBOARD_KEY_STATE_PRESSED);
}
static void PICOFB_WAYLAND_kb_keymap(void* d, struct wl_keyboard* k, uint32_t f, int32_t fd, uint32_t s) {(void)d; (void)k; (void)f; (void)s; close(fd);}
static void PICOFB_WAYLAND_kb_enter(void* d, struct wl_keyboard* k, uint32_t s, struct wl_surface* su, struct wl_array* keys) {(void)d; (void)k; (void)s; (void)su; (void)keys;}
static void PICOFB_WAYLAND_kb_leave(void* d, struct wl_keyboard* k, uint32_t s, struct wl_surface* su) {(void)k; (void)s; (void)su; PICOFB__release_all((PICOFB_Window*)d);}
static void PICOFB_WAYLAND_kb_mods(void* d, struct wl_keyboard* k, uint32_t s, uint32_t dep, uint32_t lat, uint32_t lock, uint32_t g) {(void)d; (void)k; (void)s; (void)dep; (void)lat; (void)lock; (void)g;}
static void PICOFB_WAYLAND_kb_repeat(void* d, struct wl_keyboard* k, int32_t rate, int32_t delay) {(void)d; (void)k; (void)rate; (void)delay;}
static const struct wl_keyboard_listener PICOFB_WAYLAND_kb_listener = {PICOFB_WAYLAND_kb_keymap, PICOFB_WAYLAND_kb_enter, PICOFB_WAYLAND_kb_leave, PICOFB_WAYLAND_kb_key, PICOFB_WAYLAND_kb_mods, PICOFB_WAYLAND_kb_repeat};

static void PICOFB_WAYLAND_ptr_enter(void* d, struct wl_pointer* p, uint32_t serial, struct wl_surface* su, wl_fixed_t x, wl_fixed_t y) {
    (void)su;
    PICOFB_Window* win = (PICOFB_Window*)d;
    PICOFB_Backend* b = &win->backend;
    b->enter_serial = serial;
    b->last_x = wl_fixed_to_int(x);
    b->last_y = wl_fixed_to_int(y);
    if (!b->capture) PICOFB__mouse_pos(win, b->last_x, b->last_y);
    if (b->hide_cursor) wl_pointer_set_cursor(p, serial, NULL, 0, 0);
}
static void PICOFB_WAYLAND_ptr_leave(void* d, struct wl_pointer* p, uint32_t s, struct wl_surface* su) {(void)d; (void)p; (void)s; (void)su;}
static void PICOFB_WAYLAND_ptr_motion(void* d, struct wl_pointer* p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    (void)p; (void)t;
    PICOFB_Window* win = (PICOFB_Window*)d;
    PICOFB_Backend* b = &win->backend;
    int32_t ix = wl_fixed_to_int(x), iy = wl_fixed_to_int(y);
    if (b->capture) PICOFB__mouse_rel(win, ix - b->last_x, iy - b->last_y);
    else PICOFB__mouse_pos(win, ix, iy);
    b->last_x = ix;
    b->last_y = iy;
}
static void PICOFB_WAYLAND_ptr_button(void* d, struct wl_pointer* p, uint32_t serial, uint32_t t, uint32_t button, uint32_t state) {
    (void)p; (void)serial; (void)t;
    PICOFB_Window* win = (PICOFB_Window*)d;
    bool down = state == WL_POINTER_BUTTON_STATE_PRESSED;
    switch (button) {
        case BTN_LEFT: PICOFB__button(win, 0, down); break;
        case BTN_MIDDLE: PICOFB__button(win, 1, down); break;
        case BTN_RIGHT: PICOFB__button(win, 2, down); break;
    }
}
static void PICOFB_WAYLAND_ptr_axis(void* d, struct wl_pointer* p, uint32_t t, uint32_t axis, wl_fixed_t v) {
    (void)p; (void)t;
    if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL && v != 0) PICOFB__scroll((PICOFB_Window*)d, v > 0 ? -1 : 1);
}
static void PICOFB_WAYLAND_ptr_frame(void* d, struct wl_pointer* p) {(void)d; (void)p;}
static void PICOFB_WAYLAND_ptr_axis_source(void* d, struct wl_pointer* p, uint32_t s) {(void)d; (void)p; (void)s;}
static void PICOFB_WAYLAND_ptr_axis_stop(void* d, struct wl_pointer* p, uint32_t t, uint32_t a) {(void)d; (void)p; (void)t; (void)a;}
static void PICOFB_WAYLAND_ptr_axis_discrete(void* d, struct wl_pointer* p, uint32_t a, int32_t v) {(void)d; (void)p; (void)a; (void)v;}
static void PICOFB_WAYLAND_ptr_axis_value120(void* d, struct wl_pointer* p, uint32_t a, int32_t v) {(void)d; (void)p; (void)a; (void)v;}
static void PICOFB_WAYLAND_ptr_axis_relative_direction(void* d, struct wl_pointer* p, uint32_t a, uint32_t dir) {(void)d; (void)p; (void)a; (void)dir;}
static const struct wl_pointer_listener PICOFB_WAYLAND_ptr_listener = {PICOFB_WAYLAND_ptr_enter, PICOFB_WAYLAND_ptr_leave, PICOFB_WAYLAND_ptr_motion, PICOFB_WAYLAND_ptr_button, PICOFB_WAYLAND_ptr_axis, PICOFB_WAYLAND_ptr_frame, PICOFB_WAYLAND_ptr_axis_source, PICOFB_WAYLAND_ptr_axis_stop, PICOFB_WAYLAND_ptr_axis_discrete, PICOFB_WAYLAND_ptr_axis_value120, PICOFB_WAYLAND_ptr_axis_relative_direction};

static void PICOFB_WAYLAND_release_keyboard(PICOFB_Backend* b) {
    if (!b->keyboard) return;
    if (wl_keyboard_get_version(b->keyboard) >= WL_KEYBOARD_RELEASE_SINCE_VERSION) wl_keyboard_release(b->keyboard);
    else wl_keyboard_destroy(b->keyboard);
    b->keyboard = NULL;
}
static void PICOFB_WAYLAND_release_pointer(PICOFB_Backend* b) {
    if (!b->pointer) return;
    if (wl_pointer_get_version(b->pointer) >= WL_POINTER_RELEASE_SINCE_VERSION) wl_pointer_release(b->pointer);
    else wl_pointer_destroy(b->pointer);
    b->pointer = NULL;
}
static void PICOFB_WAYLAND_seat_caps(void* d, struct wl_seat* s, uint32_t caps) {
    PICOFB_Window* win = (PICOFB_Window*)d;
    PICOFB_Backend* b = &win->backend;
    bool has_keyboard = caps & WL_SEAT_CAPABILITY_KEYBOARD, has_pointer = caps & WL_SEAT_CAPABILITY_POINTER;
    if (has_keyboard && !b->keyboard) {
        b->keyboard = wl_seat_get_keyboard(s);
        wl_keyboard_add_listener(b->keyboard, &PICOFB_WAYLAND_kb_listener, win);
    }
    else if (!has_keyboard) PICOFB_WAYLAND_release_keyboard(b);
    if (has_pointer && !b->pointer) {
        b->pointer = wl_seat_get_pointer(s);
        wl_pointer_add_listener(b->pointer, &PICOFB_WAYLAND_ptr_listener, win);
    }
    else if (!has_pointer) PICOFB_WAYLAND_release_pointer(b);
}
static void PICOFB_WAYLAND_seat_name(void* d, struct wl_seat* s, const char* n) {(void)d; (void)s; (void)n;}
static const struct wl_seat_listener PICOFB_WAYLAND_seat_listener = {PICOFB_WAYLAND_seat_caps, PICOFB_WAYLAND_seat_name};

static void PICOFB_WAYLAND_xdg_surf_cfg(void* d, struct xdg_surface* xs, uint32_t serial) {
    xdg_surface_ack_configure(xs, serial);
    if (d) *(bool*)d = true;
}
static const struct xdg_surface_listener PICOFB_WAYLAND_xdg_surf_listener = {PICOFB_WAYLAND_xdg_surf_cfg};
static void PICOFB_WAYLAND_xdg_top_cfg(void* d, struct xdg_toplevel* t, int32_t w, int32_t h, struct wl_array* s) {(void)d; (void)t; (void)w; (void)h; (void)s;}
static void PICOFB_WAYLAND_xdg_top_close(void* d, struct xdg_toplevel* t) {(void)t; ((PICOFB_Window*)d)->quit = true;}
static void PICOFB_WAYLAND_xdg_top_cfg_bounds(void* d, struct xdg_toplevel* t, int32_t w, int32_t h) {(void)d; (void)t; (void)w; (void)h;}
static void PICOFB_WAYLAND_xdg_top_wm_caps(void* d, struct xdg_toplevel* t, struct wl_array* c) {(void)d; (void)t; (void)c;}
static const struct xdg_toplevel_listener PICOFB_WAYLAND_xdg_top_listener = {PICOFB_WAYLAND_xdg_top_cfg, PICOFB_WAYLAND_xdg_top_close, PICOFB_WAYLAND_xdg_top_cfg_bounds, PICOFB_WAYLAND_xdg_top_wm_caps};
#ifdef PICOFB_DOUBLE_BUFFER
static void PICOFB_WAYLAND_buffer_release(void* d, struct wl_buffer* buffer) {(void)buffer; *(bool*)d = false;}
static const struct wl_buffer_listener PICOFB_WAYLAND_buffer_listener = {PICOFB_WAYLAND_buffer_release};
#endif
static void PICOFB_WAYLAND_xdg_ping(void* d, struct xdg_wm_base* x, uint32_t serial) {(void)d; xdg_wm_base_pong(x, serial);}
static const struct xdg_wm_base_listener PICOFB_WAYLAND_xdg_listener = {PICOFB_WAYLAND_xdg_ping};

typedef struct {
    PICOFB_Window* win;
    struct wl_compositor* compositor;
    struct wl_shm* shm;
} PICOFB_WAYLAND_Globals;

#define PICOFB_WAYLAND_MIN(a, b) ((a) < (b) ? (a) : (b))
static void PICOFB_WAYLAND_reg_global(void* d, struct wl_registry* r, uint32_t name, const char* iface, uint32_t version) {
    PICOFB_WAYLAND_Globals* g = (PICOFB_WAYLAND_Globals*)d;
    PICOFB_Backend* b = &g->win->backend;
    if (strcmp(iface, wl_compositor_interface.name) == 0 && !g->compositor) g->compositor = (struct wl_compositor*)wl_registry_bind(r, name, &wl_compositor_interface, PICOFB_WAYLAND_MIN(version, 4));
    else if (strcmp(iface, wl_shm_interface.name) == 0 && !g->shm) g->shm = (struct wl_shm*)wl_registry_bind(r, name, &wl_shm_interface, 1);
    else if (strcmp(iface, xdg_wm_base_interface.name) == 0 && !b->xdg_wm_base) {
        b->xdg_wm_base = (struct xdg_wm_base*)wl_registry_bind(r, name, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(b->xdg_wm_base, &PICOFB_WAYLAND_xdg_listener, g->win);
    }
    else if (strcmp(iface, wl_seat_interface.name) == 0 && !b->seat) {
        b->seat = (struct wl_seat*)wl_registry_bind(r, name, &wl_seat_interface, PICOFB_WAYLAND_MIN(version, 5));
        wl_seat_add_listener(b->seat, &PICOFB_WAYLAND_seat_listener, g->win);
    }
}
static void PICOFB_WAYLAND_reg_remove(void* d, struct wl_registry* r, uint32_t name) {(void)d; (void)r; (void)name;}
static const struct wl_registry_listener PICOFB_WAYLAND_reg_listener = {PICOFB_WAYLAND_reg_global, PICOFB_WAYLAND_reg_remove};

static inline int32_t PICOFB_WAYLAND_memfd_create(const char* name, uint32_t flags) {
    #ifdef PICOFB_WAYLAND_OLD_MEMFD
    return (int32_t)syscall(SYS_memfd_create, name, flags);
    #else
    return memfd_create(name, flags);
    #endif
}

#define PICOFB_WAYLAND_MAX_OUTPUTS 8
typedef struct {
    struct wl_output* output;
    int32_t width, height, scale, transform;
} PICOFB_WAYLAND_Output;
typedef struct {
    PICOFB_WAYLAND_Output outputs[PICOFB_WAYLAND_MAX_OUTPUTS];
    int32_t count;
} PICOFB_WAYLAND_Outputs;
static void PICOFB_WAYLAND_out_geometry(void* d, struct wl_output* o, int32_t x, int32_t y, int32_t pw, int32_t ph, int32_t sp, const char* make, const char* model, int32_t transform) {
    (void)o; (void)x; (void)y; (void)pw; (void)ph; (void)sp; (void)make; (void)model;
    ((PICOFB_WAYLAND_Output*)d)->transform = transform;
}
static void PICOFB_WAYLAND_out_mode(void* d, struct wl_output* o, uint32_t flags, int32_t w, int32_t h, int32_t refresh) {
    (void)o; (void)refresh;
    PICOFB_WAYLAND_Output* out = (PICOFB_WAYLAND_Output*)d;
    if (flags & WL_OUTPUT_MODE_CURRENT) {out->width = w; out->height = h;}
}
static void PICOFB_WAYLAND_out_done(void* d, struct wl_output* o) {(void)d; (void)o;}
static void PICOFB_WAYLAND_out_scale(void* d, struct wl_output* o, int32_t factor) {(void)o; ((PICOFB_WAYLAND_Output*)d)->scale = factor;}
static const struct wl_output_listener PICOFB_WAYLAND_out_listener = {
    .geometry = PICOFB_WAYLAND_out_geometry, .mode = PICOFB_WAYLAND_out_mode, .done = PICOFB_WAYLAND_out_done, .scale = PICOFB_WAYLAND_out_scale,
};
static void PICOFB_WAYLAND_info_global(void* d, struct wl_registry* r, uint32_t name, const char* iface, uint32_t version) {
    PICOFB_WAYLAND_Outputs* outs = (PICOFB_WAYLAND_Outputs*)d;
    if (strcmp(iface, wl_output_interface.name) != 0 || outs->count >= PICOFB_WAYLAND_MAX_OUTPUTS) return;
    PICOFB_WAYLAND_Output* out = &outs->outputs[outs->count++];
    out->scale = 1;
    out->output = (struct wl_output*)wl_registry_bind(r, name, &wl_output_interface, PICOFB_WAYLAND_MIN(version, 2));
    wl_output_add_listener(out->output, &PICOFB_WAYLAND_out_listener, out);
}
static const struct wl_registry_listener PICOFB_WAYLAND_info_listener = {PICOFB_WAYLAND_info_global, PICOFB_WAYLAND_reg_remove};

static bool PICOFB_WAYLAND_flush(struct wl_display* display) {
    while (wl_display_flush(display) < 0) {
        if (errno != EAGAIN) return false;
        struct pollfd pfd = {wl_display_get_fd(display), POLLOUT, 0};
        if (poll(&pfd, 1, -1) < 0 && errno != EINTR) return false;
    }
    return true;
}

static void PICOFB_WAYLAND_size_limits(PICOFB_Backend* b, bool fixed) {
    xdg_toplevel_set_min_size(b->xdg_toplevel, fixed ? b->width : 0, fixed ? b->height : 0);
    xdg_toplevel_set_max_size(b->xdg_toplevel, fixed ? b->width : 0, fixed ? b->height : 0);
}

PICOFB_DEF bool PICOFB_init(const char* window_title, uint16_t width, uint16_t height, PICOFB_Window* picofb_window) {
    if (!picofb_window) return false;
    memset(picofb_window, 0, sizeof(PICOFB_Window));
    if (!width || !height) return false;
    PICOFB_Backend* b = &picofb_window->backend;
    b->width = width; b->height = height;
    b->display = wl_display_connect(NULL);
    if (!b->display) {PICOFB_cleanup(picofb_window); return false;}
    #ifdef PICOFB_DOUBLE_BUFFER
    b->queue = wl_display_create_queue(b->display);
    #endif
    PICOFB_WAYLAND_Globals g = {picofb_window, NULL, NULL};
    struct wl_registry* registry = wl_display_get_registry(b->display);
    wl_registry_add_listener(registry, &PICOFB_WAYLAND_reg_listener, &g);
    int32_t roundtrip = wl_display_roundtrip(b->display);
    wl_registry_destroy(registry);
    size_t size = (size_t)width * height * sizeof(uint32_t), total = size * PICOFB_BUFFER_COUNT;
    int32_t fd = -1;
    bool configured = false;
    if (roundtrip < 0 || !g.compositor || !g.shm || !b->xdg_wm_base || total > INT32_MAX) goto done;
    b->surface = wl_compositor_create_surface(g.compositor);
    b->xdg_surface = xdg_wm_base_get_xdg_surface(b->xdg_wm_base, b->surface);
    xdg_surface_add_listener(b->xdg_surface, &PICOFB_WAYLAND_xdg_surf_listener, &configured);
    b->xdg_toplevel = xdg_surface_get_toplevel(b->xdg_surface);
    xdg_toplevel_add_listener(b->xdg_toplevel, &PICOFB_WAYLAND_xdg_top_listener, picofb_window);
    xdg_toplevel_set_title(b->xdg_toplevel, window_title ? window_title : "");
    PICOFB_WAYLAND_size_limits(b, true);
    fd = PICOFB_WAYLAND_memfd_create("picofb", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, (off_t)total) < 0) goto done;
    void* data = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) goto done;
    picofb_window->frame_buffer = (uint32_t*)data;
    struct wl_shm_pool* pool = wl_shm_create_pool(g.shm, fd, (int32_t)total);
    for (uint8_t i = 0; i < PICOFB_BUFFER_COUNT; ++i) {
        b->buffers[i] = wl_shm_pool_create_buffer(pool, (int32_t)(i * size), width, height, width * (int32_t)sizeof(uint32_t), WL_SHM_FORMAT_XRGB8888);
        #ifdef PICOFB_DOUBLE_BUFFER
        wl_proxy_set_queue((struct wl_proxy*)b->buffers[i], b->queue);
        wl_buffer_add_listener(b->buffers[i], &PICOFB_WAYLAND_buffer_listener, &b->busy[i]);
        #endif
    }
    wl_shm_pool_destroy(pool);
    wl_surface_commit(b->surface);
    while (!configured && !picofb_window->quit) if (wl_display_dispatch(b->display) < 0) goto done;
done:
    if (fd >= 0) close(fd);
    if (g.compositor) wl_compositor_destroy(g.compositor);
    if (g.shm) wl_shm_destroy(g.shm);
    if (b->xdg_surface) wl_proxy_set_user_data((struct wl_proxy*)b->xdg_surface, NULL);
    if (!configured) PICOFB_cleanup(picofb_window);
    return configured;
}

PICOFB_DEF void PICOFB_frame(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    uint8_t i = 0;
    #ifdef PICOFB_DOUBLE_BUFFER
    i = b->current;
    #endif
    wl_surface_attach(b->surface, b->buffers[i], 0, 0);
    wl_surface_damage(b->surface, 0, 0, b->width, b->height);
    wl_surface_commit(b->surface);
    if (!PICOFB_WAYLAND_flush(b->display)) {picofb_window->quit = true; return;}
    #ifdef PICOFB_DOUBLE_BUFFER
    size_t count = (size_t)b->width * b->height;
    uint32_t* base = picofb_window->frame_buffer - (size_t)i * count;
    b->busy[i] = true;
    b->current = (uint8_t)(i ^ 1);
    picofb_window->frame_buffer = base + (size_t)b->current * count;
    while (b->busy[b->current])
        if (wl_display_dispatch_queue(b->display, b->queue) < 0) {picofb_window->quit = true; return;}
    #endif
}

PICOFB_DEF void PICOFB_update(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    struct wl_display* d = b->display;
    PICOFB__begin_events(picofb_window, b->capture);
    while (wl_display_prepare_read(d) != 0)
        if (wl_display_dispatch_pending(d) < 0) {picofb_window->quit = true; return;}
    if (!PICOFB_WAYLAND_flush(d)) {wl_display_cancel_read(d); picofb_window->quit = true; return;}
    struct pollfd pfd = {wl_display_get_fd(d), POLLIN, 0};
    if (poll(&pfd, 1, 0) > 0) {
        if (wl_display_read_events(d) < 0) {picofb_window->quit = true; return;}
    }
    else wl_display_cancel_read(d);
    if (wl_display_dispatch_pending(d) < 0) picofb_window->quit = true;
}

PICOFB_DEF void PICOFB_control(PICOFB_Window* picofb_window, PICOFB_Control control) {
    PICOFB_Backend* b = &picofb_window->backend;
    if (control.mouse_capture) picofb_window->input.mouse.x = picofb_window->input.mouse.y = 0;
    else if (b->capture) PICOFB__mouse_pos(picofb_window, b->last_x, b->last_y);
    b->capture = control.mouse_capture;
    b->hide_cursor = control.mouse_hide || control.mouse_capture;
    if (b->hide_cursor && b->pointer && b->enter_serial) wl_pointer_set_cursor(b->pointer, b->enter_serial, NULL, 0, 0);
    if (control.fullscreen) {
        PICOFB_WAYLAND_size_limits(b, false);
        xdg_toplevel_set_fullscreen(b->xdg_toplevel, NULL);
    }
    else {
        xdg_toplevel_unset_fullscreen(b->xdg_toplevel);
        PICOFB_WAYLAND_size_limits(b, true);
    }
    PICOFB_WAYLAND_flush(b->display);
}

PICOFB_DEF PICOFB_Info PICOFB_info(void) {
    PICOFB_Info info = {0, 0};
    struct wl_display* display = wl_display_connect(NULL);
    if (!display) return info;
    PICOFB_WAYLAND_Outputs outs;
    memset(&outs, 0, sizeof(outs));
    struct wl_registry* registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &PICOFB_WAYLAND_info_listener, &outs);
    wl_display_roundtrip(display);
    wl_display_roundtrip(display);
    int32_t best_w = 0, best_h = 0;
    for (int32_t i = 0; i < outs.count; ++i) {
        PICOFB_WAYLAND_Output* o = &outs.outputs[i];
        bool rotated = o->transform & 1;
        int32_t scale = o->scale > 0 ? o->scale : 1;
        int32_t w = (rotated ? o->height : o->width) / scale, h = (rotated ? o->width : o->height) / scale;
        if ((int64_t)w * h > (int64_t)best_w * best_h) {best_w = w; best_h = h;}
        wl_output_destroy(o->output);
    }
    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    info.max_x = PICOFB__clampu16(best_w);
    info.max_y = PICOFB__clampu16(best_h);
    return info;
}

PICOFB_DEF void PICOFB_cleanup(PICOFB_Window* picofb_window) {
    if (!picofb_window || !picofb_window->backend.width) return;
    PICOFB_Backend* b = &picofb_window->backend;
    size_t count = (size_t)b->width * b->height;
    uint32_t* base = picofb_window->frame_buffer;
    #ifdef PICOFB_DOUBLE_BUFFER
    if (base) base -= (size_t)b->current * count;
    #endif
    if (base) munmap(base, count * sizeof(uint32_t) * PICOFB_BUFFER_COUNT);
    for (uint8_t i = 0; i < PICOFB_BUFFER_COUNT; ++i) if (b->buffers[i]) wl_buffer_destroy(b->buffers[i]);
    PICOFB_WAYLAND_release_keyboard(b);
    PICOFB_WAYLAND_release_pointer(b);
    if (b->seat) wl_seat_destroy(b->seat);
    if (b->xdg_toplevel) xdg_toplevel_destroy(b->xdg_toplevel);
    if (b->xdg_surface) xdg_surface_destroy(b->xdg_surface);
    if (b->surface) wl_surface_destroy(b->surface);
    if (b->xdg_wm_base) xdg_wm_base_destroy(b->xdg_wm_base);
    #ifdef PICOFB_DOUBLE_BUFFER
    if (b->queue) wl_event_queue_destroy(b->queue);
    #endif
    if (b->display) wl_display_disconnect(b->display);
    memset(picofb_window, 0, sizeof(PICOFB_Window));
}

#endif // PICOFB_WAYLAND_BACKEND

//================================================================================================================================

#ifdef PICOFB_FBDEV_BACKEND

static inline PICOFB_Key PICOFB_FBDEV_itt(uint16_t keycode) {
    switch(keycode) {
        case KEY_A: return PICOFB_Key_a;
        case KEY_B: return PICOFB_Key_b;
        case KEY_C: return PICOFB_Key_c;
        case KEY_D: return PICOFB_Key_d;
        case KEY_E: return PICOFB_Key_e;
        case KEY_F: return PICOFB_Key_f;
        case KEY_G: return PICOFB_Key_g;
        case KEY_H: return PICOFB_Key_h;
        case KEY_I: return PICOFB_Key_i;
        case KEY_J: return PICOFB_Key_j;
        case KEY_K: return PICOFB_Key_k;
        case KEY_L: return PICOFB_Key_l;
        case KEY_M: return PICOFB_Key_m;
        case KEY_N: return PICOFB_Key_n;
        case KEY_O: return PICOFB_Key_o;
        case KEY_P: return PICOFB_Key_p;
        case KEY_Q: return PICOFB_Key_q;
        case KEY_R: return PICOFB_Key_r;
        case KEY_S: return PICOFB_Key_s;
        case KEY_T: return PICOFB_Key_t;
        case KEY_U: return PICOFB_Key_u;
        case KEY_V: return PICOFB_Key_v;
        case KEY_W: return PICOFB_Key_w;
        case KEY_X: return PICOFB_Key_x;
        case KEY_Y: return PICOFB_Key_y;
        case KEY_Z: return PICOFB_Key_z;
        case KEY_0: return PICOFB_Key_0;
        case KEY_1: return PICOFB_Key_1;
        case KEY_2: return PICOFB_Key_2;
        case KEY_3: return PICOFB_Key_3;
        case KEY_4: return PICOFB_Key_4;
        case KEY_5: return PICOFB_Key_5;
        case KEY_6: return PICOFB_Key_6;
        case KEY_7: return PICOFB_Key_7;
        case KEY_8: return PICOFB_Key_8;
        case KEY_9: return PICOFB_Key_9;
        case KEY_F1: return PICOFB_Key_F1;
        case KEY_F2: return PICOFB_Key_F2;
        case KEY_F3: return PICOFB_Key_F3;
        case KEY_F4: return PICOFB_Key_F4;
        case KEY_F5: return PICOFB_Key_F5;
        case KEY_F6: return PICOFB_Key_F6;
        case KEY_F7: return PICOFB_Key_F7;
        case KEY_F8: return PICOFB_Key_F8;
        case KEY_F9: return PICOFB_Key_F9;
        case KEY_F10: return PICOFB_Key_F10;
        case KEY_F11: return PICOFB_Key_F11;
        case KEY_F12: return PICOFB_Key_F12;
        case KEY_UP: return PICOFB_Key_UP;
        case KEY_DOWN: return PICOFB_Key_DOWN;
        case KEY_LEFT: return PICOFB_Key_LEFT;
        case KEY_RIGHT: return PICOFB_Key_RIGHT;
        case KEY_ESC: return PICOFB_Key_ESC;
        case KEY_SPACE: return PICOFB_Key_SPACE;
        case KEY_ENTER: return PICOFB_Key_ENTER;
        case KEY_TAB: return PICOFB_Key_TAB;
        case KEY_BACKSPACE: return PICOFB_Key_BACKSPACE;
        case KEY_DELETE: return PICOFB_Key_DELETE;
        case KEY_INSERT: return PICOFB_Key_INSERT;
        case KEY_HOME: return PICOFB_Key_HOME;
        case KEY_END: return PICOFB_Key_END;
        case KEY_PAGEUP: return PICOFB_Key_PAGEUP;
        case KEY_PAGEDOWN: return PICOFB_Key_PAGEDOWN;
        case KEY_LEFTSHIFT: return PICOFB_Key_LSHIFT;
        case KEY_RIGHTSHIFT: return PICOFB_Key_RSHIFT;
        case KEY_LEFTCTRL: return PICOFB_Key_LCTRL;
        case KEY_RIGHTCTRL: return PICOFB_Key_RCTRL;
        case KEY_LEFTALT: return PICOFB_Key_LALT;
        case KEY_RIGHTALT: return PICOFB_Key_RALT;
        case KEY_LEFTMETA: return PICOFB_Key_LSUPER;
        case KEY_RIGHTMETA: return PICOFB_Key_RSUPER;
        case KEY_MINUS: return PICOFB_Key_MINUS;
        case KEY_EQUAL: return PICOFB_Key_EQUALS;
        case KEY_LEFTBRACE: return PICOFB_Key_LBRACKET;
        case KEY_RIGHTBRACE: return PICOFB_Key_RBRACKET;
        case KEY_BACKSLASH: return PICOFB_Key_BACKSLASH;
        case KEY_SEMICOLON: return PICOFB_Key_SEMICOLON;
        case KEY_APOSTROPHE: return PICOFB_Key_APOSTROPHE;
        case KEY_COMMA: return PICOFB_Key_COMMA;
        case KEY_DOT: return PICOFB_Key_PERIOD;
        case KEY_SLASH: return PICOFB_Key_SLASH;
        case KEY_GRAVE: return PICOFB_Key_GRAVE;
        case KEY_CAPSLOCK: return PICOFB_Key_CAPSLOCK;
        default: return PICOFB_Key_UNKNOWN;
    }
}

#define PICOFB_FBDEV_LONGS(bits) ((bits) / (sizeof(long) * 8) + 1)

static inline bool PICOFB_FBDEV_has_bit(const unsigned long* bits, uint32_t bit) {
    return (bits[bit / (sizeof(long) * 8)] >> (bit % (sizeof(long) * 8))) & 1UL;
}

static void PICOFB_FBDEV_scan_devices(PICOFB_Backend* b) {
    DIR* dir = opendir("/dev/input");
    if (!dir) return;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && b->input_fd_count < PICOFB_FBDEV_MAX_DEVICES) {
        if (strncmp(entry->d_name, "event", 5) != 0) continue;
        char path[300];
        snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
        int32_t fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        unsigned long ev_bits[PICOFB_FBDEV_LONGS(EV_MAX)] = {0};
        unsigned long key_bits[PICOFB_FBDEV_LONGS(KEY_MAX)] = {0};
        unsigned long rel_bits[PICOFB_FBDEV_LONGS(REL_MAX)] = {0};
        ioctl(fd, EVIOCGBIT(0, sizeof(ev_bits)), ev_bits);
        if (PICOFB_FBDEV_has_bit(ev_bits, EV_KEY)) ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits);
        if (PICOFB_FBDEV_has_bit(ev_bits, EV_REL)) ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel_bits)), rel_bits);
        bool keyboard = PICOFB_FBDEV_has_bit(key_bits, KEY_A);
        bool mouse = PICOFB_FBDEV_has_bit(key_bits, BTN_LEFT) && PICOFB_FBDEV_has_bit(rel_bits, REL_X) && PICOFB_FBDEV_has_bit(rel_bits, REL_Y);
        if (keyboard || mouse) b->input_fds[b->input_fd_count++] = fd;
        else close(fd);
    }
    closedir(dir);
}

static int32_t PICOFB_FBDEV_open(struct fb_var_screeninfo* vinfo, struct fb_fix_screeninfo* finfo) {
    int32_t fd = open(PICOFB_FBDEV_DEVICE, O_RDWR | O_CLOEXEC);
    if (fd < 0) return -1;
    if (ioctl(fd, FBIOGET_VSCREENINFO, vinfo) < 0 || (finfo && ioctl(fd, FBIOGET_FSCREENINFO, finfo) < 0)) {close(fd); return -1;}
    return fd;
}

PICOFB_DEF bool PICOFB_init(const char* window_title, uint16_t width, uint16_t height, PICOFB_Window* picofb_window) {
    (void)window_title;
    if (!picofb_window) return false;
    memset(picofb_window, 0, sizeof(PICOFB_Window));
    if (!width || !height) return false;
    PICOFB_Backend* b = &picofb_window->backend;
    b->width = width; b->height = height;
    size_t bytes = (size_t)width * height * sizeof(uint32_t);
    picofb_window->frame_buffer = (uint32_t*)PICOFB_MALLOC(bytes);
    if (!picofb_window->frame_buffer) {PICOFB_cleanup(picofb_window); return false;}
    memset(picofb_window->frame_buffer, 0, bytes);
    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    int32_t fd = PICOFB_FBDEV_open(&vinfo, &finfo);
    if (fd < 0) {PICOFB_cleanup(picofb_window); return false;}
    if (vinfo.bits_per_pixel != 32 || vinfo.red.offset != 16 || vinfo.green.offset != 8 || vinfo.blue.offset != 0) {close(fd); PICOFB_cleanup(picofb_window); return false;}
    b->stride = finfo.line_length;
    b->screen_width = vinfo.xres;
    b->screen_height = vinfo.yres;
    b->fb_size = finfo.smem_len;
    b->fb_mem = (uint8_t*)mmap(NULL, b->fb_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (b->fb_mem == MAP_FAILED) {b->fb_mem = NULL; PICOFB_cleanup(picofb_window); return false;}
    b->origin = b->fb_mem + (size_t)vinfo.yoffset * b->stride + (size_t)vinfo.xoffset * sizeof(uint32_t);
    for (uint32_t y = 0; y < b->screen_height; ++y) memset(b->origin + (size_t)y * b->stride, 0, (size_t)b->screen_width * sizeof(uint32_t));
    PICOFB_FBDEV_scan_devices(b);
    if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &b->saved_termios) == 0) {
        struct termios t = b->saved_termios;
        t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &t);
        b->termios_saved = true;
    }
    if (isatty(STDOUT_FILENO)) {fputs("\033[?25l", stdout); fflush(stdout);}
    PICOFB__mouse_pos(picofb_window, width / 2, height / 2);
    return true;
}

PICOFB_DEF void PICOFB_frame(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    int32_t view_x = ((int32_t)b->screen_width - b->width) / 2, view_y = ((int32_t)b->screen_height - b->height) / 2;
    int32_t src_x = view_x < 0 ? -view_x : 0, src_y = view_y < 0 ? -view_y : 0;
    int32_t dst_x = view_x > 0 ? view_x : 0, dst_y = view_y > 0 ? view_y : 0;
    int32_t copy_w = PICOFB__clamp(b->width - src_x, 0, (int32_t)b->screen_width - dst_x);
    int32_t copy_h = PICOFB__clamp(b->height - src_y, 0, (int32_t)b->screen_height - dst_y);
    const uint32_t* src = picofb_window->frame_buffer + (size_t)src_y * b->width + src_x;
    uint8_t* dst = b->origin + (size_t)dst_y * b->stride + (size_t)dst_x * sizeof(uint32_t);
    for (int32_t y = 0; y < copy_h; ++y) memcpy(dst + (size_t)y * b->stride, src + (size_t)y * b->width, (size_t)copy_w * sizeof(uint32_t));
    if (b->hide_cursor) return;
    const PICOFB_Mouse* m = &picofb_window->input.mouse;
    int32_t cx = m->x - src_x, cy = m->y - src_y;
    if (cx >= 0 && cy >= 0 && cx < copy_w && cy < copy_h) ((uint32_t*)(dst + (size_t)cy * b->stride))[cx] = src[(size_t)cy * b->width + cx] ^ 0x00FFFFFFu;
}

PICOFB_DEF void PICOFB_update(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    const PICOFB_Mouse* m = &picofb_window->input.mouse;
    PICOFB__begin_events(picofb_window, b->capture);
    for (int32_t i = 0; i < b->input_fd_count; ++i) {
        if (b->input_fds[i] < 0) continue;
        struct input_event ev;
        ssize_t n;
        while ((n = read(b->input_fds[i], &ev, sizeof(ev))) == (ssize_t)sizeof(ev)) {
            if (ev.type == EV_KEY) {
                bool down = ev.value != 0;
                switch (ev.code) {
                    case BTN_LEFT: PICOFB__button(picofb_window, 0, down); break;
                    case BTN_MIDDLE: PICOFB__button(picofb_window, 1, down); break;
                    case BTN_RIGHT: PICOFB__button(picofb_window, 2, down); break;
                    default: PICOFB__key(picofb_window, PICOFB_FBDEV_itt(ev.code), down);
                }
            }
            else if (ev.type == EV_REL) {
                int32_t dx = ev.code == REL_X ? ev.value : 0, dy = ev.code == REL_Y ? ev.value : 0;
                if (ev.code == REL_WHEEL) PICOFB__scroll(picofb_window, ev.value);
                else if (b->capture) PICOFB__mouse_rel(picofb_window, dx, dy);
                else PICOFB__mouse_pos(picofb_window, m->x + dx, m->y + dy);
            }
        }
        if (n < 0 && errno == ENODEV) {close(b->input_fds[i]); b->input_fds[i] = -1;}
    }
}

PICOFB_DEF void PICOFB_control(PICOFB_Window* picofb_window, PICOFB_Control control) {
    PICOFB_Backend* b = &picofb_window->backend;
    if (control.mouse_capture) picofb_window->input.mouse.x = picofb_window->input.mouse.y = 0;
    else if (b->capture) PICOFB__mouse_pos(picofb_window, b->width / 2, b->height / 2);
    b->capture = control.mouse_capture;
    b->hide_cursor = control.mouse_hide || control.mouse_capture;
}

PICOFB_DEF PICOFB_Info PICOFB_info(void) {
    PICOFB_Info info = {0, 0};
    struct fb_var_screeninfo vinfo;
    int32_t fd = PICOFB_FBDEV_open(&vinfo, NULL);
    if (fd < 0) return info;
    close(fd);
    info.max_x = PICOFB__clampu16((int32_t)vinfo.xres);
    info.max_y = PICOFB__clampu16((int32_t)vinfo.yres);
    return info;
}

PICOFB_DEF void PICOFB_cleanup(PICOFB_Window* picofb_window) {
    if (!picofb_window || !picofb_window->backend.width) return;
    PICOFB_Backend* b = &picofb_window->backend;
    for (int32_t i = 0; i < b->input_fd_count; ++i) if (b->input_fds[i] >= 0) close(b->input_fds[i]);
    if (b->termios_saved) {
        tcflush(STDIN_FILENO, TCIFLUSH);
        tcsetattr(STDIN_FILENO, TCSANOW, &b->saved_termios);
    }
    if (b->fb_mem) {
        if (isatty(STDOUT_FILENO)) {fputs("\033[?25h", stdout); fflush(stdout);}
        munmap(b->fb_mem, b->fb_size);
    }
    if (picofb_window->frame_buffer) PICOFB_FREE(picofb_window->frame_buffer);
    memset(picofb_window, 0, sizeof(PICOFB_Window));
}

#endif // PICOFB_FBDEV_BACKEND

//================================================================================================================================

#ifdef PICOFB_WIN32_BACKEND

static inline PICOFB_Key PICOFB_WIN32_itt(WPARAM vk, LPARAM lparam) {
    bool extended = (lparam & 0x01000000) != 0;
    switch(vk) {
        case 'A': return PICOFB_Key_a;
        case 'B': return PICOFB_Key_b;
        case 'C': return PICOFB_Key_c;
        case 'D': return PICOFB_Key_d;
        case 'E': return PICOFB_Key_e;
        case 'F': return PICOFB_Key_f;
        case 'G': return PICOFB_Key_g;
        case 'H': return PICOFB_Key_h;
        case 'I': return PICOFB_Key_i;
        case 'J': return PICOFB_Key_j;
        case 'K': return PICOFB_Key_k;
        case 'L': return PICOFB_Key_l;
        case 'M': return PICOFB_Key_m;
        case 'N': return PICOFB_Key_n;
        case 'O': return PICOFB_Key_o;
        case 'P': return PICOFB_Key_p;
        case 'Q': return PICOFB_Key_q;
        case 'R': return PICOFB_Key_r;
        case 'S': return PICOFB_Key_s;
        case 'T': return PICOFB_Key_t;
        case 'U': return PICOFB_Key_u;
        case 'V': return PICOFB_Key_v;
        case 'W': return PICOFB_Key_w;
        case 'X': return PICOFB_Key_x;
        case 'Y': return PICOFB_Key_y;
        case 'Z': return PICOFB_Key_z;
        case '0': return PICOFB_Key_0;
        case '1': return PICOFB_Key_1;
        case '2': return PICOFB_Key_2;
        case '3': return PICOFB_Key_3;
        case '4': return PICOFB_Key_4;
        case '5': return PICOFB_Key_5;
        case '6': return PICOFB_Key_6;
        case '7': return PICOFB_Key_7;
        case '8': return PICOFB_Key_8;
        case '9': return PICOFB_Key_9;
        case VK_F1: return PICOFB_Key_F1;
        case VK_F2: return PICOFB_Key_F2;
        case VK_F3: return PICOFB_Key_F3;
        case VK_F4: return PICOFB_Key_F4;
        case VK_F5: return PICOFB_Key_F5;
        case VK_F6: return PICOFB_Key_F6;
        case VK_F7: return PICOFB_Key_F7;
        case VK_F8: return PICOFB_Key_F8;
        case VK_F9: return PICOFB_Key_F9;
        case VK_F10: return PICOFB_Key_F10;
        case VK_F11: return PICOFB_Key_F11;
        case VK_F12: return PICOFB_Key_F12;
        case VK_UP: return PICOFB_Key_UP;
        case VK_DOWN: return PICOFB_Key_DOWN;
        case VK_LEFT: return PICOFB_Key_LEFT;
        case VK_RIGHT: return PICOFB_Key_RIGHT;
        case VK_ESCAPE: return PICOFB_Key_ESC;
        case VK_SPACE: return PICOFB_Key_SPACE;
        case VK_RETURN: return PICOFB_Key_ENTER;
        case VK_TAB: return PICOFB_Key_TAB;
        case VK_BACK: return PICOFB_Key_BACKSPACE;
        case VK_DELETE: return PICOFB_Key_DELETE;
        case VK_INSERT: return PICOFB_Key_INSERT;
        case VK_HOME: return PICOFB_Key_HOME;
        case VK_END: return PICOFB_Key_END;
        case VK_PRIOR: return PICOFB_Key_PAGEUP;
        case VK_NEXT: return PICOFB_Key_PAGEDOWN;
        case VK_SHIFT: return (((lparam >> 16) & 0xFF) == 0x36) ? PICOFB_Key_RSHIFT : PICOFB_Key_LSHIFT;
        case VK_CONTROL: return extended ? PICOFB_Key_RCTRL : PICOFB_Key_LCTRL;
        case VK_MENU: return extended ? PICOFB_Key_RALT : PICOFB_Key_LALT;
        case VK_LWIN: return PICOFB_Key_LSUPER;
        case VK_RWIN: return PICOFB_Key_RSUPER;
        case VK_OEM_MINUS: return PICOFB_Key_MINUS;
        case VK_OEM_PLUS: return PICOFB_Key_EQUALS;
        case VK_OEM_4: return PICOFB_Key_LBRACKET;
        case VK_OEM_6: return PICOFB_Key_RBRACKET;
        case VK_OEM_5: return PICOFB_Key_BACKSLASH;
        case VK_OEM_1: return PICOFB_Key_SEMICOLON;
        case VK_OEM_7: return PICOFB_Key_APOSTROPHE;
        case VK_OEM_COMMA: return PICOFB_Key_COMMA;
        case VK_OEM_PERIOD: return PICOFB_Key_PERIOD;
        case VK_OEM_2: return PICOFB_Key_SLASH;
        case VK_OEM_3: return PICOFB_Key_GRAVE;
        case VK_CAPITAL: return PICOFB_Key_CAPSLOCK;
        default: return PICOFB_Key_UNKNOWN;
    }
}

#define PICOFB_WIN32_STYLE (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define PICOFB_WIN32_IDC_ARROW MAKEINTRESOURCEA(32512)
#define PICOFB_WIN32_IDI_APPLICATION MAKEINTRESOURCEA(32512)

static void PICOFB_WIN32_class_name(const PICOFB_Window* picofb_window, char out[32]) {
    snprintf(out, 32, "PICOFB_%p", (const void*)picofb_window);
}
static POINT PICOFB_WIN32_view(const PICOFB_Backend* b) {
    RECT r;
    GetClientRect(b->hwnd, &r);
    POINT p = {(r.right - b->width) / 2, (r.bottom - b->height) / 2};
    return p;
}
static void PICOFB_WIN32_mouse_pos(PICOFB_Window* picofb_window, int32_t x, int32_t y) {
    POINT v = PICOFB_WIN32_view(&picofb_window->backend);
    PICOFB__mouse_pos(picofb_window, x - v.x, y - v.y);
}

static LRESULT CALLBACK PICOFB_WIN32_window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (msg == WM_NCCREATE) SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTA*)lparam)->lpCreateParams);
    PICOFB_Window* window = (PICOFB_Window*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    if (!window) return DefWindowProcA(hwnd, msg, wparam, lparam);
    PICOFB_Backend* b = &window->backend;
    switch (msg) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if (!(lparam & 0x40000000)) PICOFB__key(window, PICOFB_WIN32_itt(wparam, lparam), true);
            if (msg == WM_SYSKEYDOWN && wparam == VK_F4) break; // Alt+F4
            return 0;
        case WM_KEYUP:
        case WM_SYSKEYUP:
            PICOFB__key(window, PICOFB_WIN32_itt(wparam, lparam), false);
            return 0;
        case WM_KILLFOCUS:
            PICOFB__release_all(window);
            if (b->capture) ClipCursor(NULL);
            return 0;
        case WM_LBUTTONDOWN: case WM_LBUTTONUP:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP:
            PICOFB__button(window, 0, (wparam & MK_LBUTTON) != 0);
            PICOFB__button(window, 1, (wparam & MK_MBUTTON) != 0);
            PICOFB__button(window, 2, (wparam & MK_RBUTTON) != 0);
            if (wparam & (MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)) SetCapture(hwnd); else ReleaseCapture();
            if (!b->capture) PICOFB_WIN32_mouse_pos(window, (short)LOWORD(lparam), (short)HIWORD(lparam));
            return 0;
        case WM_MOUSEMOVE:
            if (!b->capture) PICOFB_WIN32_mouse_pos(window, (short)LOWORD(lparam), (short)HIWORD(lparam));
            return 0;
        case WM_MOUSEWHEEL:
            b->wheel_acc += GET_WHEEL_DELTA_WPARAM(wparam);
            PICOFB__scroll(window, b->wheel_acc / WHEEL_DELTA);
            b->wheel_acc %= WHEEL_DELTA;
            return 0;
        case WM_INPUT: {
            RAWINPUT ri;
            UINT size = sizeof(ri);
            if (b->capture && GetRawInputData((HRAWINPUT)lparam, RID_INPUT, &ri, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
                PICOFB__mouse_rel(window, ri.data.mouse.lLastX, ri.data.mouse.lLastY);
            break;
        }
        case WM_SETCURSOR:
            if (LOWORD(lparam) == HTCLIENT && !GetClassLongPtrA(hwnd, GCLP_HCURSOR)) {SetCursor(NULL); return TRUE;}
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_CLOSE:
            window->quit = true;
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

PICOFB_DEF bool PICOFB_init(const char* window_title, uint16_t width, uint16_t height, PICOFB_Window* picofb_window) {
    if (!picofb_window) return false;
    memset(picofb_window, 0, sizeof(PICOFB_Window));
    if (!width || !height) return false;
    PICOFB_Backend* b = &picofb_window->backend;
    b->width = width; b->height = height;
    HINSTANCE instance = GetModuleHandleA(NULL);
    char class_name[32];
    PICOFB_WIN32_class_name(picofb_window, class_name);
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = PICOFB_WIN32_window_proc;
    wc.hInstance = instance;
    wc.hIcon = wc.hIconSm = LoadIconA(NULL, PICOFB_WIN32_IDI_APPLICATION);
    wc.hCursor = LoadCursorA(NULL, PICOFB_WIN32_IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = class_name;
    if (!RegisterClassExA(&wc)) {PICOFB_cleanup(picofb_window); return false;}
    RECT rect = {0, 0, width, height};
    AdjustWindowRect(&rect, PICOFB_WIN32_STYLE, FALSE);
    b->hwnd = CreateWindowExA(0, class_name, window_title ? window_title : "", PICOFB_WIN32_STYLE, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, instance, picofb_window);
    if (!b->hwnd) {PICOFB_cleanup(picofb_window); return false;}
    b->hdc = GetDC(b->hwnd);
    if (!b->hdc) {PICOFB_cleanup(picofb_window); return false;}
    b->hdc_mem = CreateCompatibleDC(b->hdc);
    if (!b->hdc_mem) {PICOFB_cleanup(picofb_window); return false;}
    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -(LONG)height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    b->hbitmap = CreateDIBSection(b->hdc_mem, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!b->hbitmap) {PICOFB_cleanup(picofb_window); return false;}
    picofb_window->frame_buffer = (uint32_t*)bits;
    SelectObject(b->hdc_mem, b->hbitmap);
    RAWINPUTDEVICE mouse = {0x01, 0x02, 0, b->hwnd};
    RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
    ShowWindow(b->hwnd, SW_SHOW);
    return true;
}

PICOFB_DEF void PICOFB_frame(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    RECT r;
    GetClientRect(b->hwnd, &r);
    int32_t x0 = (r.right - b->width) / 2, y0 = (r.bottom - b->height) / 2;
    int32_t x1 = x0 + b->width, y1 = y0 + b->height;
    BitBlt(b->hdc, x0, y0, b->width, b->height, b->hdc_mem, 0, 0, SRCCOPY);
    if (x0 > 0 || y0 > 0) {
        PatBlt(b->hdc, 0, 0, r.right, y0, BLACKNESS);
        PatBlt(b->hdc, 0, y1, r.right, r.bottom - y1, BLACKNESS);
        PatBlt(b->hdc, 0, y0, x0, b->height, BLACKNESS);
        PatBlt(b->hdc, x1, y0, r.right - x1, b->height, BLACKNESS);
    }
    GdiFlush();
}

PICOFB_DEF void PICOFB_update(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    PICOFB__begin_events(picofb_window, b->capture);
    MSG msg;
    while (PeekMessageA(&msg, b->hwnd, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (b->capture && GetForegroundWindow() == b->hwnd) {
        RECT r;
        GetClientRect(b->hwnd, &r);
        MapWindowPoints(b->hwnd, NULL, (POINT*)&r, 2);
        ClipCursor(&r);
    }
}

PICOFB_DEF void PICOFB_control(PICOFB_Window* picofb_window, PICOFB_Control control) {
    PICOFB_Backend* b = &picofb_window->backend;
    POINT cursor = {0, 0};
    GetCursorPos(&cursor);
    if (control.mouse_capture) picofb_window->input.mouse.x = picofb_window->input.mouse.y = 0;
    else {
        if (b->capture && GetForegroundWindow() == b->hwnd) ClipCursor(NULL);
        POINT p = cursor;
        if (ScreenToClient(b->hwnd, &p)) PICOFB_WIN32_mouse_pos(picofb_window, p.x, p.y);
    }
    b->capture = control.mouse_capture;

    bool fullscreen = (GetWindowLongA(b->hwnd, GWL_STYLE) & WS_POPUP) != 0;
    MONITORINFO mi = {0};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoA(MonitorFromWindow(b->hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    if (control.fullscreen && !fullscreen) {
        RECT m = mi.rcMonitor;
        SetWindowLongA(b->hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(b->hwnd, HWND_TOP, m.left, m.top, m.right - m.left, m.bottom - m.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    }
    else if (!control.fullscreen && fullscreen) {
        RECT r = {0, 0, b->width, b->height}, work = mi.rcWork;
        AdjustWindowRect(&r, PICOFB_WIN32_STYLE, FALSE);
        int32_t w = r.right - r.left, h = r.bottom - r.top;
        SetWindowLongA(b->hwnd, GWL_STYLE, PICOFB_WIN32_STYLE | WS_VISIBLE);
        SetWindowPos(b->hwnd, NULL, work.left + (work.right - work.left - w) / 2, work.top + (work.bottom - work.top - h) / 2, w, h, SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    bool hide = control.mouse_hide || control.mouse_capture;
    SetClassLongPtrA(b->hwnd, GCLP_HCURSOR, hide ? 0 : (LONG_PTR)LoadCursorA(NULL, PICOFB_WIN32_IDC_ARROW));
    SetCursorPos(cursor.x, cursor.y);
}

PICOFB_DEF PICOFB_Info PICOFB_info(void) {
    PICOFB_Info info = {PICOFB__clampu16(GetSystemMetrics(SM_CXSCREEN)), PICOFB__clampu16(GetSystemMetrics(SM_CYSCREEN))};
    return info;
}

PICOFB_DEF void PICOFB_cleanup(PICOFB_Window* picofb_window) {
    if (!picofb_window || !picofb_window->backend.width) return;
    PICOFB_Backend* b = &picofb_window->backend;
    if (b->capture && b->hwnd && GetForegroundWindow() == b->hwnd) ClipCursor(NULL);
    if (b->hdc_mem) DeleteDC(b->hdc_mem);
    if (b->hbitmap) DeleteObject(b->hbitmap);
    if (b->hdc) ReleaseDC(b->hwnd, b->hdc);
    if (b->hwnd) {
        RAWINPUTDEVICE mouse = {0x01, 0x02, RIDEV_REMOVE, NULL};
        RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
        SetWindowLongPtrA(b->hwnd, GWLP_USERDATA, 0);
        DestroyWindow(b->hwnd);
    }
    char class_name[32];
    PICOFB_WIN32_class_name(picofb_window, class_name);
    UnregisterClassA(class_name, GetModuleHandleA(NULL));
    memset(picofb_window, 0, sizeof(PICOFB_Window));
}

#endif // PICOFB_WIN32_BACKEND

//================================================================================================================================

#ifdef PICOFB_SDL_BACKEND

static inline PICOFB_Key PICOFB_SDL_itt(SDL_Scancode sc) {
    switch(sc) {
        case SDL_SCANCODE_A: return PICOFB_Key_a;
        case SDL_SCANCODE_B: return PICOFB_Key_b;
        case SDL_SCANCODE_C: return PICOFB_Key_c;
        case SDL_SCANCODE_D: return PICOFB_Key_d;
        case SDL_SCANCODE_E: return PICOFB_Key_e;
        case SDL_SCANCODE_F: return PICOFB_Key_f;
        case SDL_SCANCODE_G: return PICOFB_Key_g;
        case SDL_SCANCODE_H: return PICOFB_Key_h;
        case SDL_SCANCODE_I: return PICOFB_Key_i;
        case SDL_SCANCODE_J: return PICOFB_Key_j;
        case SDL_SCANCODE_K: return PICOFB_Key_k;
        case SDL_SCANCODE_L: return PICOFB_Key_l;
        case SDL_SCANCODE_M: return PICOFB_Key_m;
        case SDL_SCANCODE_N: return PICOFB_Key_n;
        case SDL_SCANCODE_O: return PICOFB_Key_o;
        case SDL_SCANCODE_P: return PICOFB_Key_p;
        case SDL_SCANCODE_Q: return PICOFB_Key_q;
        case SDL_SCANCODE_R: return PICOFB_Key_r;
        case SDL_SCANCODE_S: return PICOFB_Key_s;
        case SDL_SCANCODE_T: return PICOFB_Key_t;
        case SDL_SCANCODE_U: return PICOFB_Key_u;
        case SDL_SCANCODE_V: return PICOFB_Key_v;
        case SDL_SCANCODE_W: return PICOFB_Key_w;
        case SDL_SCANCODE_X: return PICOFB_Key_x;
        case SDL_SCANCODE_Y: return PICOFB_Key_y;
        case SDL_SCANCODE_Z: return PICOFB_Key_z;
        case SDL_SCANCODE_0: return PICOFB_Key_0;
        case SDL_SCANCODE_1: return PICOFB_Key_1;
        case SDL_SCANCODE_2: return PICOFB_Key_2;
        case SDL_SCANCODE_3: return PICOFB_Key_3;
        case SDL_SCANCODE_4: return PICOFB_Key_4;
        case SDL_SCANCODE_5: return PICOFB_Key_5;
        case SDL_SCANCODE_6: return PICOFB_Key_6;
        case SDL_SCANCODE_7: return PICOFB_Key_7;
        case SDL_SCANCODE_8: return PICOFB_Key_8;
        case SDL_SCANCODE_9: return PICOFB_Key_9;
        case SDL_SCANCODE_F1: return PICOFB_Key_F1;
        case SDL_SCANCODE_F2: return PICOFB_Key_F2;
        case SDL_SCANCODE_F3: return PICOFB_Key_F3;
        case SDL_SCANCODE_F4: return PICOFB_Key_F4;
        case SDL_SCANCODE_F5: return PICOFB_Key_F5;
        case SDL_SCANCODE_F6: return PICOFB_Key_F6;
        case SDL_SCANCODE_F7: return PICOFB_Key_F7;
        case SDL_SCANCODE_F8: return PICOFB_Key_F8;
        case SDL_SCANCODE_F9: return PICOFB_Key_F9;
        case SDL_SCANCODE_F10: return PICOFB_Key_F10;
        case SDL_SCANCODE_F11: return PICOFB_Key_F11;
        case SDL_SCANCODE_F12: return PICOFB_Key_F12;
        case SDL_SCANCODE_UP: return PICOFB_Key_UP;
        case SDL_SCANCODE_DOWN: return PICOFB_Key_DOWN;
        case SDL_SCANCODE_LEFT: return PICOFB_Key_LEFT;
        case SDL_SCANCODE_RIGHT: return PICOFB_Key_RIGHT;
        case SDL_SCANCODE_ESCAPE: return PICOFB_Key_ESC;
        case SDL_SCANCODE_SPACE: return PICOFB_Key_SPACE;
        case SDL_SCANCODE_RETURN: return PICOFB_Key_ENTER;
        case SDL_SCANCODE_TAB: return PICOFB_Key_TAB;
        case SDL_SCANCODE_BACKSPACE: return PICOFB_Key_BACKSPACE;
        case SDL_SCANCODE_DELETE: return PICOFB_Key_DELETE;
        case SDL_SCANCODE_INSERT: return PICOFB_Key_INSERT;
        case SDL_SCANCODE_HOME: return PICOFB_Key_HOME;
        case SDL_SCANCODE_END: return PICOFB_Key_END;
        case SDL_SCANCODE_PAGEUP: return PICOFB_Key_PAGEUP;
        case SDL_SCANCODE_PAGEDOWN: return PICOFB_Key_PAGEDOWN;
        case SDL_SCANCODE_LSHIFT: return PICOFB_Key_LSHIFT;
        case SDL_SCANCODE_RSHIFT: return PICOFB_Key_RSHIFT;
        case SDL_SCANCODE_LCTRL: return PICOFB_Key_LCTRL;
        case SDL_SCANCODE_RCTRL: return PICOFB_Key_RCTRL;
        case SDL_SCANCODE_LALT: return PICOFB_Key_LALT;
        case SDL_SCANCODE_RALT: return PICOFB_Key_RALT;
        case SDL_SCANCODE_LGUI: return PICOFB_Key_LSUPER;
        case SDL_SCANCODE_RGUI: return PICOFB_Key_RSUPER;
        case SDL_SCANCODE_MINUS: return PICOFB_Key_MINUS;
        case SDL_SCANCODE_EQUALS: return PICOFB_Key_EQUALS;
        case SDL_SCANCODE_LEFTBRACKET: return PICOFB_Key_LBRACKET;
        case SDL_SCANCODE_RIGHTBRACKET: return PICOFB_Key_RBRACKET;
        case SDL_SCANCODE_BACKSLASH: return PICOFB_Key_BACKSLASH;
        case SDL_SCANCODE_SEMICOLON: return PICOFB_Key_SEMICOLON;
        case SDL_SCANCODE_APOSTROPHE: return PICOFB_Key_APOSTROPHE;
        case SDL_SCANCODE_COMMA: return PICOFB_Key_COMMA;
        case SDL_SCANCODE_PERIOD: return PICOFB_Key_PERIOD;
        case SDL_SCANCODE_SLASH: return PICOFB_Key_SLASH;
        case SDL_SCANCODE_GRAVE: return PICOFB_Key_GRAVE;
        case SDL_SCANCODE_CAPSLOCK: return PICOFB_Key_CAPSLOCK;
        default: return PICOFB_Key_UNKNOWN;
    }
}

static SDL_Point PICOFB_SDL_view(const PICOFB_Backend* b) {
    int32_t w = 0, h = 0;
    SDL_GetWindowSize(b->window, &w, &h);
    SDL_Point p = {(w - b->width) / 2, (h - b->height) / 2};
    return p;
}

PICOFB_DEF bool PICOFB_init(const char* window_title, uint16_t width, uint16_t height, PICOFB_Window* picofb_window) {
    if (!picofb_window) return false;
    memset(picofb_window, 0, sizeof(PICOFB_Window));
    if (!width || !height) return false;
    PICOFB_Backend* b = &picofb_window->backend;
    b->width = width; b->height = height;
    size_t bytes = (size_t)width * height * sizeof(uint32_t);
    picofb_window->frame_buffer = (uint32_t*)PICOFB_MALLOC(bytes);
    if (!picofb_window->frame_buffer) {PICOFB_cleanup(picofb_window); return false;}
    memset(picofb_window->frame_buffer, 0, bytes);
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {PICOFB_cleanup(picofb_window); return false;}
    b->window = SDL_CreateWindow(window_title ? window_title : "", width, height, 0);
    if (!b->window) {SDL_QuitSubSystem(SDL_INIT_VIDEO); PICOFB_cleanup(picofb_window); return false;}
    SDL_SetWindowPosition(b->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    b->renderer = SDL_CreateRenderer(b->window, NULL);
    if (!b->renderer) {PICOFB_cleanup(picofb_window); return false;}
    b->texture = SDL_CreateTexture(b->renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!b->texture) {PICOFB_cleanup(picofb_window); return false;}
    SDL_SetTextureBlendMode(b->texture, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(b->texture, SDL_SCALEMODE_NEAREST);
    return true;
}

PICOFB_DEF void PICOFB_frame(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    SDL_UpdateTexture(b->texture, NULL, picofb_window->frame_buffer, b->width * (int32_t)sizeof(uint32_t));
    int32_t ww = 0, wh = 0, pw = 0, ph = 0;
    SDL_GetWindowSize(b->window, &ww, &wh);
    SDL_GetRenderOutputSize(b->renderer, &pw, &ph);
    float sx = ww > 0 ? (float)pw / (float)ww : 1.0f, sy = wh > 0 ? (float)ph / (float)wh : 1.0f;
    SDL_Point v = PICOFB_SDL_view(b);
    SDL_FRect dst = {(float)v.x * sx, (float)v.y * sy, (float)b->width * sx, (float)b->height * sy};
    SDL_SetRenderDrawColor(b->renderer, 0, 0, 0, 255);
    SDL_RenderClear(b->renderer);
    SDL_RenderTexture(b->renderer, b->texture, NULL, &dst);
    SDL_RenderPresent(b->renderer);
}

PICOFB_DEF void PICOFB_update(PICOFB_Window* picofb_window) {
    PICOFB_Backend* b = &picofb_window->backend;
    bool capture = SDL_GetWindowRelativeMouseMode(b->window);
    SDL_Point v = PICOFB_SDL_view(b);
    PICOFB__begin_events(picofb_window, capture);
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                PICOFB__key(picofb_window, PICOFB_SDL_itt(ev.key.scancode), ev.type == SDL_EVENT_KEY_DOWN);
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                PICOFB__release_all(picofb_window);
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (ev.button.button >= SDL_BUTTON_LEFT && ev.button.button <= SDL_BUTTON_RIGHT)
                    PICOFB__button(picofb_window, (uint8_t)(ev.button.button - SDL_BUTTON_LEFT), ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
                break;
            case SDL_EVENT_MOUSE_MOTION:
                if (capture) {
                    b->rel_x += ev.motion.xrel;
                    b->rel_y += ev.motion.yrel;
                    int32_t dx = (int32_t)b->rel_x, dy = (int32_t)b->rel_y;
                    b->rel_x -= (float)dx;
                    b->rel_y -= (float)dy;
                    PICOFB__mouse_rel(picofb_window, dx, dy);
                }
                else PICOFB__mouse_pos(picofb_window, (int32_t)ev.motion.x - v.x, (int32_t)ev.motion.y - v.y);
                break;
            case SDL_EVENT_MOUSE_WHEEL: {
                b->wheel_acc += ev.wheel.y;
                int32_t steps = (int32_t)b->wheel_acc;
                b->wheel_acc -= (float)steps;
                PICOFB__scroll(picofb_window, steps);
                break;
            }
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            case SDL_EVENT_QUIT:
                picofb_window->quit = true;
                break;
        }
    }
}

PICOFB_DEF void PICOFB_control(PICOFB_Window* picofb_window, PICOFB_Control control) {
    PICOFB_Backend* b = &picofb_window->backend;
    if (control.mouse_capture) picofb_window->input.mouse.x = picofb_window->input.mouse.y = 0;
    else if (SDL_GetWindowRelativeMouseMode(b->window)) {
        float x = 0.0f, y = 0.0f;
        SDL_GetMouseState(&x, &y);
        SDL_Point v = PICOFB_SDL_view(b);
        PICOFB__mouse_pos(picofb_window, (int32_t)x - v.x, (int32_t)y - v.y);
    }
    SDL_SetWindowRelativeMouseMode(b->window, control.mouse_capture);
    b->rel_x = b->rel_y = 0.0f;
    if (control.mouse_hide) SDL_HideCursor(); else SDL_ShowCursor();
    SDL_SetWindowFullscreen(b->window, control.fullscreen);
}

PICOFB_DEF PICOFB_Info PICOFB_info(void) {
    PICOFB_Info info = {0, 0};
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) return info;
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    if (mode) {
        info.max_x = PICOFB__clampu16(mode->w);
        info.max_y = PICOFB__clampu16(mode->h);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return info;
}

PICOFB_DEF void PICOFB_cleanup(PICOFB_Window* picofb_window) {
    if (!picofb_window || !picofb_window->backend.width) return;
    PICOFB_Backend* b = &picofb_window->backend;
    if (b->texture) SDL_DestroyTexture(b->texture);
    if (b->renderer) SDL_DestroyRenderer(b->renderer);
    if (b->window) {
        SDL_DestroyWindow(b->window);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
    if (picofb_window->frame_buffer) PICOFB_FREE(picofb_window->frame_buffer);
    memset(picofb_window, 0, sizeof(PICOFB_Window));
}

#endif // PICOFB_SDL_BACKEND

//================================================================================================================================

#endif // PICOFB_IMPLEMENTATION

//================================================================================================================================
// UTIL FUNCTIONS
//================================================================================================================================

static inline uint32_t PICOFB_color_argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;}

static inline void PICOFB_set_pixel(PICOFB_Window* picofb_window, uint16_t x, uint16_t y, uint32_t color) {
    if (x < picofb_window->backend.width && y < picofb_window->backend.height) picofb_window->frame_buffer[(size_t)y * picofb_window->backend.width + x] = color;
}

static inline void PICOFB_clear(PICOFB_Window* picofb_window) {
    memset(picofb_window->frame_buffer, 0, (size_t)picofb_window->backend.width * picofb_window->backend.height * sizeof(uint32_t));
}

static inline bool PICOFB_key_pressed(const PICOFB_Window* picofb_window, PICOFB_Key key) {
    return key > PICOFB_Key_UNKNOWN && key < PICOFB_Key_COUNT && picofb_window->input.keyboard[key];
}

static inline bool PICOFB_save_ppm(const PICOFB_Window* picofb_window, const char* path) {
    uint16_t width = picofb_window->backend.width, height = picofb_window->backend.height;
    uint8_t* row = (uint8_t*)PICOFB_MALLOC((size_t)width * 3);
    if (!row) return false;
    FILE* f = fopen(path, "wb");
    if (!f) {PICOFB_FREE(row); return false;}
    bool ok = fprintf(f, "P6\n%u %u\n255\n", (unsigned)width, (unsigned)height) > 0;
    for (uint16_t y = 0; y < height && ok; ++y) {
        const uint32_t* src = picofb_window->frame_buffer + (size_t)y * width;
        for (uint16_t x = 0; x < width; ++x) {
            row[x * 3 + 0] = (uint8_t)(src[x] >> 16);
            row[x * 3 + 1] = (uint8_t)(src[x] >> 8);
            row[x * 3 + 2] = (uint8_t)src[x];
        }
        ok = fwrite(row, 3, width, f) == width;
    }
    ok = (fclose(f) == 0) && ok;
    PICOFB_FREE(row);
    return ok;
}

//================================================================================================================================

#endif // PICOFB_H_

/*
LICENSE:
    MIT License

    Copyright (c) 2025 Arin Upadhyay

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
*/

