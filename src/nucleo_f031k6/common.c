/**
 * @file: nucleo_f031k6/common.c
 * @desc: Common GPIO and peripheral utility implementations for STM32F031K6
 * @auth: James Farrelly (C24402114)
 */

#include <stm32f031x6.h>
#include <nucleo_f031k6/common.h>

void set_nucleo_f031k6_pin_mode(GPIO_TypeDef* port, uint8_t bit, uint32_t mode)
{
    port->MODER = (port->MODER & ~(3u << bit)) | (mode << bit);
}

void set_nucleo_f031k6_pull_mode(GPIO_TypeDef* port, uint8_t bit, uint32_t mode)
{
    port->PUPDR = (port->PUPDR & ~(3u << bit)) | (mode << bit);
}

bool get_nucleo_f031k6_idr_bit(GPIO_TypeDef* port, uint32_t bit, uint8_t mode)
{
    bool high = (port->IDR & bit) != 0;

    /* with a pull-up, pressed means low; otherwise pressed means high */
    return (mode == INPUTMODE_PULLUP) ? !high : high;
}