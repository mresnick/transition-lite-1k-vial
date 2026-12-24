// SPDX-License-Identifier: GPL-2.0-or-later
//
// One RGB Matrix driver for two WS2812 chains, each streamed by PWM + circular DMA
// (the method of QMK's ws2812_pwm.c, adapted from joewa/WS2812-LED-Driver_ChibiOS):
//   keys:      B13, TIM1_CH1N, DMA1 channel 5 (TIM1_UP), 90 LEDs
//   underglow: A2,  TIM2_CH3,  DMA1 channel 2 (TIM2_UP), 26 LEDs
#include "quantum.h"
#include "rgb_matrix.h"
#include <hal.h>

_Static_assert(RGB_MATRIX_LED_COUNT == KEY_LED_COUNT + UNDERGLOW_LED_COUNT, "LED counts must add up");

#define TICK_HZ (CPU_CLOCK / 2)
#define BIT_TICKS (TICK_HZ / 800000)              // 1.25 us, the WS2812 standard
#define T0H ((TICK_HZ / 1000000) * 350 / 1000)
#define T1H ((TICK_HZ / 1000000) * 800 / 1000)
#define RESET_BITS 240                            // at least 300 us low latches the frame
#define FRAME(leds) ((leds)*24 + RESET_BITS)

static uint8_t key_frame[FRAME(KEY_LED_COUNT)];
static uint8_t glow_frame[FRAME(UNDERGLOW_LED_COUNT)];
static uint8_t colors[RGB_MATRIX_LED_COUNT][3];   // GRB
static bool    dirty = true;

static const PWMConfig key_pwm = {
    .frequency = TICK_HZ,
    .period    = BIT_TICKS,
    .channels  = {[0] = {.mode = PWM_COMPLEMENTARY_OUTPUT_ACTIVE_HIGH}},
    .dier      = TIM_DIER_UDE,
};
static const PWMConfig glow_pwm = {
    .frequency = TICK_HZ,
    .period    = BIT_TICKS,
    .channels  = {[2] = {.mode = PWM_OUTPUT_ACTIVE_HIGH}},
    .dier      = TIM_DIER_UDE,
};

static void start_chain(PWMDriver *pwm, const PWMConfig *cfg, uint8_t channel, const stm32_dma_stream_t *dma, uint8_t *frame, uint16_t leds) {
    memset(frame, T0H, leds * 24);
    memset(frame + leds * 24, 0, RESET_BITS);

    dmaStreamAlloc(dma - STM32_DMA_STREAM(0), 10, NULL, NULL);
    dmaStreamSetPeripheral(dma, &pwm->tim->CCR[channel]);
    dmaStreamSetMemory0(dma, frame);
    dmaStreamSetTransactionSize(dma, FRAME(leds));
    dmaStreamSetMode(dma, STM32_DMA_CR_DIR_M2P | STM32_DMA_CR_PSIZE_HWORD | STM32_DMA_CR_MSIZE_BYTE | STM32_DMA_CR_MINC | STM32_DMA_CR_CIRC | STM32_DMA_CR_PL(3));
    dmaStreamEnable(dma);

    pwmStart(pwm, cfg);
    pwmEnableChannel(pwm, channel, 0);
}

static void dual_init(void) {
    palSetLineMode(B13, PAL_MODE_ALTERNATE_PUSHPULL);
    palSetLineMode(A2, PAL_MODE_ALTERNATE_PUSHPULL);
    start_chain(&PWMD1, &key_pwm, 0, STM32_DMA1_STREAM5, key_frame, KEY_LED_COUNT);
    start_chain(&PWMD2, &glow_pwm, 2, STM32_DMA1_STREAM2, glow_frame, UNDERGLOW_LED_COUNT);
}

static void dual_set_color(int index, uint8_t r, uint8_t g, uint8_t b) {
    if (index < 0 || index >= RGB_MATRIX_LED_COUNT) return;
    uint8_t *c = colors[index];
    if (c[0] == g && c[1] == r && c[2] == b) return;
    c[0]  = g;
    c[1]  = r;
    c[2]  = b;
    dirty = true;
}

static void dual_set_color_all(uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) dual_set_color(i, r, g, b);
}

static void dual_flush(void) {
    if (!dirty) return;
    dirty = false;
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        uint8_t *out = i < KEY_LED_COUNT ? &key_frame[i * 24] : &glow_frame[(i - KEY_LED_COUNT) * 24];
        for (int c = 0; c < 3; c++) {
            for (uint8_t mask = 0x80; mask; mask >>= 1) *out++ = (colors[i][c] & mask) ? T1H : T0H;
        }
    }
}

const rgb_matrix_driver_t rgb_matrix_driver = {
    .init          = dual_init,
    .set_color     = dual_set_color,
    .set_color_all = dual_set_color_all,
    .flush         = dual_flush,
};
