/**
 * @file: nucleo_f031k6/clock.c
 * @desc: Clock and timing implementation - PLL, SysTick, and delays
 * @auth: James Farrelly (C24402114)
 */

#include <nucleo_f031k6/clock.h>
#include <nucleo_f031k6/common.h>
#include <music.h>

volatile uint32_t nucleo_f031k6_millis = 0;

void init_nucleo_f031k6_systick(void)
{
    SysTick->LOAD = 48000 - 1;   /* counts LOAD + 1 cycles */
    SysTick->VAL = 0;
    SysTick->CTRL = 0x7;

    __asm(" cpsie i ");
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-prototypes" // Ignore missing prototypes for SysTick_Handler as it is defined by the CMSIS library
/* used: stops link time optimisation dropping it */
__attribute__((used)) void SysTick_Handler(void)
{
    nucleo_f031k6_millis++;
    tick_music();
}
#pragma clang diagnostic pop

void nucleo_f031k6_delay(uint32_t ms)
{
    uint32_t start = nucleo_f031k6_millis;

    /* subtraction can't miss the end time, and survives wraparound */
    while (nucleo_f031k6_millis - start < ms)
        __asm(" wfi ");
}

void init_nucleo_f031k6_pll(void)
{
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY);

    /* one flash wait state (needed above 24 MHz), prefetch on */
    FLASH->ACR = (FLASH->ACR & ~0x7u) | FLASH_ACR_PRFTBE | 1u;

    /* HSI/2 (4 MHz) x 12 = 48 MHz */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_PLLMUL) | RCC_CFGR_PLLMUL12;

    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}