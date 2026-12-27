/**
 * @file: nucleo_f031k6/sound.c
 * @desc: PWM-based sound generation implementation
 * @auth: James Farrelly (C24402114)
 */

#include <debug.h>
#include <notes.h>
#include <nucleo_f031k6/sound.h>
#include <nucleo_f031k6/common.h>

#define SOUND_PORT GPIOB
#define SOUND_PINOUT GPIO_MODER_MODER1_Pos

#define SOUND_CLOCK_HZ 48000000u
#define SOUND_TICK_HZ 1000000u

void init_nucleo_f031k6_sound(void)
{
	DBG_TRACE("Initializing sound on PB1");

	set_nucleo_f031k6_pin_mode(SOUND_PORT, SOUND_PINOUT, PINMODE_ALTERNATE);
	SOUND_PORT->AFR[0] &= ~(0xFu << 4); /* PB1, AF0 = TIM14_CH1 */

	RCC->APB1ENR |= RCC_APB1ENR_TIM14EN;

	TIM14->PSC = SOUND_CLOCK_HZ / SOUND_TICK_HZ - 1; /* divides by PSC + 1 */
	TIM14->ARR = 1000 - 1;
	TIM14->CCR1 = 0;																		/* start silent */
	TIM14->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1; /* PWM mode 1 */
	TIM14->CCER = TIM_CCER_CC1E;
	TIM14->EGR = TIM_EGR_UG; /* load the prescaler now */
	TIM14->CR1 = TIM_CR1_CEN;
}

void play_nucleo_f031k6_sound(uint32_t frequency)
{
	if (frequency == 0)
	{
		TIM14->CCR1 = 0; /* 0% duty holds the pin low */
		return;
	}

	uint32_t period = SOUND_TICK_HZ / frequency;

	TIM14->ARR = period - 1;
	TIM14->CCR1 = period / 2;
	TIM14->CNT = 0;
}