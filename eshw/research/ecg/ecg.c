// ecg.c  reference for the ECG benchmark: heart-rate monitor on 12-bit samples at 200 Hz.
//
//   ecg < samples.txt          prints the output words, one per line, like an ES program on port 2 (debug number)
//
// This file is the specification: every implementation (ES, RISC-V, FSM) must print exactly the same words.
// Every quantity fits a signed 32-bit word for any input 0..4095 (see README.md), so plain int32_t is exact.
// Division is C division (toward zero). The stages are numbered as in README.md.

#include <stdio.h>
#include <stdint.h>
#include "ecg.h"

static void print_word(void* user, int32_t w) {
    (void)user;
    printf("%d\n", w);
}

int main(void) {
    ECG ecg;
    ecg_init(&ecg, print_word, NULL);
    int32_t x;
    while (scanf("%d", &x) == 1) ecg_sample(&ecg, x);
    ecg_finish(&ecg);
    return 0;
}
