// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ways back to the UF2 bootloader that do not need a working keymap or USB:
//  1. Hold Esc while plugging in. Read straight from the pins before the HAL starts.
//  2. If the firmware crashes or hangs, the watchdog resets it. After three
//     starts in a row that did not get healthy, go to the bootloader.
//
// The start counter lives in a backup register: it survives a reset, not a power cycle.
#include "quantum.h"
#include "bootloader.h"
#include "boot_guard.h"
#include <hal.h>

#define GUARD_REG (BKP->DR3)
#define GUARD_TAG 0xB600
#define GUARD_MAX_STARTS 3
#define HEALTHY_MS 10000

static bool healthy = false;

void boot_guard_feed(void) {
    IWDG->KR = 0xAAAA;
}

static bool esc_is_held(void) {
    // Esc is column B7, row B9; COL2ROW: pull the row low and read the column.
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    (void)RCC->APB2ENR;
    const uint32_t crl = GPIOB->CRL, crh = GPIOB->CRH, odr = GPIOB->ODR;

    GPIOB->ODR = (GPIOB->ODR | (1U << 7)) & ~(1U << 9);                    // B7 pull-up, B9 low
    GPIOB->CRL = (GPIOB->CRL & ~(0xFU << 28)) | (0x8U << 28);              // B7 input with pull
    GPIOB->CRH = (GPIOB->CRH & ~(0xFU << 4)) | (0x2U << 4);                // B9 push-pull output
    bool held = true;
    for (int i = 0; i < 8; i++) {
        for (volatile uint32_t d = 0; d < 20000; d++) {
        }
        if (GPIOB->IDR & (1U << 7)) held = false;
    }
    // With the row released the column must read high again, or the pin is just stuck low.
    GPIOB->CRH = (GPIOB->CRH & ~(0xFU << 4)) | (0x4U << 4);                // B9 floating input
    for (volatile uint32_t d = 0; d < 20000; d++) {
    }
    if (!(GPIOB->IDR & (1U << 7))) held = false;

    GPIOB->CRL = crl;
    GPIOB->CRH = crh;
    GPIOB->ODR = odr;
    return held;
}

void early_hardware_init_pre(void) {
    RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
    (void)RCC->APB1ENR;
    PWR->CR |= PWR_CR_DBP;

    uint16_t v      = GUARD_REG;
    uint16_t starts = ((v & 0xFF00) == GUARD_TAG) ? (v & 0xFF) : 0;

    if (starts >= GUARD_MAX_STARTS || esc_is_held()) {
        GUARD_REG = GUARD_TAG;
        bootloader_jump();
    }
    GUARD_REG = GUARD_TAG | (starts + 1);

    // Independent watchdog, about 8 s (LSI ~40 kHz / 256 / 1250). A reset turns it off again.
    IWDG->KR  = 0xCCCC;
    IWDG->KR  = 0x5555;
    IWDG->PR  = 6;
    IWDG->RLR = 1250;
    IWDG->KR  = 0xAAAA;
}

void boot_guard_task(void) {
    boot_guard_feed();
    if (healthy) return;
    if (timer_read32() > HEALTHY_MS) {
        healthy   = true;
        GUARD_REG = GUARD_TAG;
    }
}
