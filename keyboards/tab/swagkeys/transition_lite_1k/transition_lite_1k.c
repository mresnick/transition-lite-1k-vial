// Copyright 2024 Clear <Clear@163.com> (original board support, qmk/qmk_firmware#24040 by tabkb)
// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"
#include "boot_guard.h"

void housekeeping_task_kb(void) {
    boot_guard_task();
    housekeeping_task_user();
}

// Called over and over while the computer sleeps, when the main loop does not run.
void suspend_power_down_kb(void) {
    boot_guard_feed();
    suspend_power_down_user();
}

bool shutdown_kb(bool jump_to_bootloader) {
    boot_guard_feed();
    return shutdown_user(jump_to_bootloader);
}

bool rgb_matrix_indicators_kb(void) {
    if (!rgb_matrix_indicators_user()) {
        return false;
    }
    if (host_keyboard_led_state().caps_lock) {
        rgb_matrix_set_color(RGB_INDEX_CAPS, 100, 100, 100);
    }
    if (host_keyboard_led_state().scroll_lock) {
        rgb_matrix_set_color(RGB_INDEX_SCROLL, 100, 100, 100);
    }
    if (layer_state_is(1)) {
        rgb_matrix_set_color(RGB_INDEX_FN, 100, 100, 100);
    }
    return true;
}

// OpenRGB places LEDs by key position and leaves out those without one. Give the underglow
// and the outer spacebar LEDs positions that no key uses; rows 6 and 7 do not exist in the matrix.
// The underglow starts at the top left and runs clockwise. Where 114 and 115 sit is not known.
// clang-format off
static const uint8_t glow_position[UNDERGLOW_LED_COUNT][2] = {
    {6, 0}, {6, 2}, {6, 3}, {6, 5}, {6, 7}, {6, 8}, {6, 10}, {6, 12}, {6, 13}, {6, 15},  // 90-99
    {6, 14}, {7, 14},                                                                    // 100-101
    {7, 15}, {7, 13}, {7, 12}, {7, 10}, {7, 8}, {7, 7}, {7, 5}, {7, 3}, {7, 2}, {7, 0},  // 102-111
    {7, 1}, {6, 1}, {6, 6}, {6, 9},                                                      // 112-115
};
// clang-format on

void vialrgb_led_position_kb(uint16_t led, uint8_t *row_col) {
    if (led >= KEY_LED_COUNT && led < RGB_MATRIX_LED_COUNT) {
        row_col[0] = glow_position[led - KEY_LED_COUNT][0];
        row_col[1] = glow_position[led - KEY_LED_COUNT][1];
    } else if (led >= 82 && led <= 86) { // spacebar, right to left; 84 is the key itself
        row_col[0] = 5;
        row_col[1] = 89 - led;
    }
}
