/**
 * A test to try by hand for bios_keyboard_handler. Written by Claude.
 */
#include "test_bios_keyboard_handler.h"

#include <stdint.h>
#include <stdio.h>

#include "../BIOS/bios_clock_services.h"
#include "../BIOS/bios_keyboard_handler.h"

#define KEYS        128
#define MAX_SHOWN   12

void test_bios_keyboard_handler() {
    bios_ticks_since_midnight_t now, last;
    unsigned presses = 0;

    printf("Hold and tap keys, several at once. ESC quits.\n");
    bios_keyboard_handler_install();
    bios_read_system_clock(&last);
    do {
        do bios_read_system_clock(&now); while (now == last);      // a frame here is a tick, 55 ms
        last = now;
        bios_keyboard_next_frame();
        printf("\rpressed %5u  down:", presses);
        int shown = 0;
        for (uint16_t key = 1; key < KEYS; ++key) {
            if (bios_is_key_pressed((bios_keyboard_scan_code_t)key)) ++presses;
            if (bios_is_key_down((bios_keyboard_scan_code_t)key) && shown < MAX_SHOWN) { printf(" %02X", key); ++shown; }
        }
        for (; shown < MAX_SHOWN; ++shown) printf("   ");
        fflush(stdout);
        bios_keyboard_flush();
    } while (!bios_is_key_pressed(SCAN_ESC));
    bios_keyboard_handler_remove();
    printf("\n%u presses\n", presses);
}
