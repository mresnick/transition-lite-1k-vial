// Copyright 2015 Jun Wako <wakojun@gmail.com>
// SPDX-License-Identifier: GPL-2.0-or-later
// LED indexes of the lock and Fn keys from qmk/qmk_firmware#24040 by tabkb.
#pragma once

// LED chains: indexes 0-89 are the keys (B13), 90-115 the underglow (A2).
#define KEY_LED_COUNT 90
#define UNDERGLOW_LED_COUNT 26

#define RGB_INDEX_CAPS 62
#define RGB_INDEX_SCROLL 14
#define RGB_INDEX_FN 80
