// DEVICE LIST:
// 0 : SCREEN
// 1 : KEYBOARD
// 2 : RNG
// 3 : TIMER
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
#include <time.h>
#include <stdio.h>

#ifdef ESVM_IMPLEMENTATION

PICOFB_Window ESVM_window = {0};

uint8_t ESVM_screen_state = 0;
ES_UWORD ESVM_screen_x = 0, ESVM_screen_y = 0;
uint8_t ESVM_screen_r = 0, ESVM_screen_g = 0, ESVM_screen_b = 0;

ES_UWORD ESVM_keyboard_key = 0;

ES_UWORD ESVM_rng_mask = 0;

time_t ESVM_timer_reference = 0;

ESVM_DEF bool ESVM_init(void) {
    if (!PICOFB_init("ESVM", ESVM_SCREEN_WIDTH, ESVM_SCREEN_HEIGHT, &ESVM_window)) return false;
    PICOFB_update(&ESVM_window);
    
    srand(time(NULL));

    ESVM_timer_reference = time(NULL);
    
    return true;
}

ESVM_DEF void ESVM_cleanup(void) {
    PICOFB_cleanup(&ESVM_window);
}

ES_DEF ES_SWORD ES_input(ES_UWORD addr) {
    switch (addr){
        case 0: 
            PICOFB_update(&ESVM_window);
            return 0;
        break; 
        case 1: 
            if (ESVM_window.quit) return 2; 
            return ESVM_window.keyboard[ESVM_keyboard_key];
        break;
        case 2: 
            return (ES_SWORD)(rand() % ESVM_rng_mask);
        break; 
        case 3: 
            return (ES_SWORD)(time(NULL) - ESVM_timer_reference);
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
                    ESVM_screen_x = data;
                    ESVM_screen_state = 1;
                break;
                case 1:
                    ESVM_screen_y = data;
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
            ESVM_rng_mask = data;
        break;
        case 3: 
            ESVM_timer_reference = time(NULL);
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
