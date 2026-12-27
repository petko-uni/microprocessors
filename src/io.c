/**
 * @file: io.c
 * @desc: Input system implementation - button handling and state management
 * @auth: James Farrelly (C24402114)
 */

#include <io.h>
#include <debug.h>

#include <nucleo_f031k6/clock.h>
#include <nucleo_f031k6/common.h>
#include <game_config.h>

#define STATUS(button) (get_nucleo_f031k6_idr_bit(BUTTON_##button##_PORT, BUTTON_##button##_BIT, \
                                                  INPUTMODE_PULLUP)                              \
                        << BUTTON_##button##_Pos)
#define INPUT(button)                                                                                   \
    do                                                                                                  \
    {                                                                                                   \
        set_nucleo_f031k6_pin_mode(BUTTON_##button##_PORT, BUTTON_##button##_PINOUT, PINMODE_INPUT);    \
        set_nucleo_f031k6_pull_mode(BUTTON_##button##_PORT, BUTTON_##button##_PINOUT, PULLMODE_PULLUP); \
    } while (0)

#define BUTTON_RIGHT_PORT GPIOB
#define BUTTON_LEFT_PORT GPIOB
#define BUTTON_UP_PORT GPIOA
#define BUTTON_DOWN_PORT GPIOA
#define BUTTON_ENTER_PORT GPIOA

#define BUTTON_RIGHT_BIT GPIO_IDR_4
#define BUTTON_LEFT_BIT GPIO_IDR_5
#define BUTTON_UP_BIT GPIO_IDR_8
#define BUTTON_DOWN_BIT GPIO_IDR_11
#define BUTTON_ENTER_BIT GPIO_IDR_0

#define BUTTON_RIGHT_PINOUT GPIO_MODER_MODER4_Pos
#define BUTTON_LEFT_PINOUT GPIO_MODER_MODER5_Pos
#define BUTTON_UP_PINOUT GPIO_MODER_MODER8_Pos
#define BUTTON_DOWN_PINOUT GPIO_MODER_MODER11_Pos
#define BUTTON_ENTER_PINOUT GPIO_MODER_MODER0_Pos

static uint8_t s_current_held = 0b00000;

void init_io()
{
    DBG_TRACE("Initializing inputs...");

    INPUT(ENTER);
    INPUT(RIGHT);
    INPUT(LEFT);
    INPUT(UP);
    INPUT(DOWN);
}

bool read_latest_input(input_status *status)
{
    static uint8_t last_raw = 0;
    static uint32_t changed_at = 0;

    uint8_t raw = STATUS(ENTER) | STATUS(RIGHT) | STATUS(LEFT) |
                  STATUS(UP) | STATUS(DOWN);
    uint32_t now = nucleo_f031k6_millis;

    if (raw != last_raw)
    {
        last_raw = raw;
        changed_at = now;
    }

    /* accept a new state only once it has stopped changing */
    uint8_t held = (now - changed_at >= DEBOUNCE_MS) ? raw : s_current_held;

    status->held = held;
    status->trigger = held & ~s_current_held;
    status->release = s_current_held & ~held;

    s_current_held = held;

    return held != 0;
}

bool any_movement_input(const input_status *const status)
{
    return (status->held & (BUTTON_RIGHT | BUTTON_LEFT | BUTTON_UP | BUTTON_DOWN)) != 0;
}