// DEVICE LIST:
// 0 : SCREEN
// 1 : KEYBOARD
// 2 : RNG SEED
// 3 : RNG VALUE
// 4 : TIMER
// 31 : DEBUG CONSOLE OUTPUT NUMBER
// 32 : DEBUG CONSOLE OUTPUT CHARACTER

#ifndef ESVM_H_
#define ESVM_H_

#include <stdbool.h>

#include "../es.h"

#define ESVM_DEF static inline

ESVM_DEF bool ESVM_init(void);
ESVM_DEF void ESVM_cleanup(void);

#ifdef ESVM_IMPLEMENTATION
#define PICOFB_IMPLEMENTATION
#endif
#include "picofb.h"

#define ESVM_SCREEN_WIDTH 256
#define ESVM_SCREEN_HEIGHT 256

#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif

#ifdef ESVM_IMPLEMENTATION

PICOFB_Window ESVM_window = {0};

uint8_t ESVM_screen_state = 0;
uint8_t ESVM_screen_x = 0, ESVM_screen_y = 0;
uint8_t ESVM_screen_r = 0, ESVM_screen_g = 0, ESVM_screen_b = 0;

ES_UWORD ESVM_keyboard_key = 0;

ES_UWORD ESVM_rng_mod = 1;
uint32_t ESVM_rng_state = 1;

uint64_t ESVM_timer_reference = 0;

static inline uint64_t ESVM_time_ms(void) {
#ifdef _WIN32
    return (uint64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
#endif
}

static inline uint32_t ESVM_rng_next(void) {
    ESVM_rng_state ^= ESVM_rng_state << 13;
    ESVM_rng_state ^= ESVM_rng_state >> 17;
    ESVM_rng_state ^= ESVM_rng_state << 5;
    return ESVM_rng_state;
}

ESVM_DEF bool ESVM_init(void) {
    if (!PICOFB_init("ESVM", ESVM_SCREEN_WIDTH, ESVM_SCREEN_HEIGHT, &ESVM_window)) return false;
    PICOFB_update(&ESVM_window);

    ESVM_timer_reference = ESVM_time_ms();
    
    return true;
}

ESVM_DEF void ESVM_cleanup(void) {
    PICOFB_cleanup(&ESVM_window);
}

ES_DEF ES_SWORD ES_input(ES_UWORD addr) {
    switch (addr){
        case 0: 
            PICOFB_frame(&ESVM_window);
            PICOFB_update(&ESVM_window);
            ESVM_screen_state = 0;
            return 0;
        break; 
        case 1: 
            PICOFB_update(&ESVM_window);
            if (ESVM_window.quit) return 2; 
            if (ESVM_keyboard_key < PICOFB_Key_COUNT) return ESVM_window.input.keyboard[ESVM_keyboard_key];
            else return 0;
        break;
        case 2: 
            return (ES_SWORD)(ES_UWORD)((uint32_t)time(NULL) ^ (uint32_t)ESVM_time_ms());
        break; 
        case 3: 
            if (ESVM_rng_mod == 0) return 0;
            else return (ES_SWORD)(ES_UWORD)(ESVM_rng_next() % ESVM_rng_mod);
        break; 
        case 4: 
        {
            uint64_t elapsed = ESVM_time_ms() - ESVM_timer_reference;
            uint64_t max = ES_UWORD_MAX >> 1;
            return (ES_SWORD)(elapsed > max ? max : elapsed);
        }
        break; 
        default : 
            return 0;
        break;
    }
    return 0;
}

ES_DEF void ES_output(ES_UWORD addr, ES_SWORD data) {
    switch (addr){
        case 0: 
            switch (ESVM_screen_state) {
                case 0:
                    ESVM_screen_x = (uint8_t)data;
                    ESVM_screen_state = 1;
                break;
                case 1:
                    ESVM_screen_y = (uint8_t)data;
                    ESVM_screen_state = 2;
                break;
                case 2:
                    ESVM_screen_r = (uint8_t)data;
                    ESVM_screen_state = 3;
                break;
                case 3:
                    ESVM_screen_g = (uint8_t)data;
                    ESVM_screen_state = 4;
                break;
                case 4:
                    ESVM_screen_b = (uint8_t)data;
                    PICOFB_set_pixel(&ESVM_window, ESVM_screen_x, ESVM_screen_y, PICOFB_color_argb(0xFF, ESVM_screen_r, ESVM_screen_g, ESVM_screen_b));
                    ESVM_screen_state = 0;
                break;
                default: break;
            }
        break;
        case 1: 
            ESVM_keyboard_key = (ES_UWORD)data;
        break;
        case 2: 
            ESVM_rng_state = (uint32_t)(ES_UWORD)data;
            if (ESVM_rng_state == 0) ESVM_rng_state = 1;
        break;
        case 3: 
            ESVM_rng_mod = (ES_UWORD)data;
        break;
        case 4: 
            ESVM_timer_reference = ESVM_time_ms();
        break; 
        case 31: 
            printf("%d\n", data);
        break;
        case 32: 
            printf("%c", data);
        break;
        default: break;
    }
}

#endif // ESVM_IMPLEMENTATION

#endif // ESVM_H_
