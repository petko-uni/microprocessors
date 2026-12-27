/**
 * @file: nucleo_f031k6/adc.c
 * @desc: ADC (Analog-to-Digital Converter) implementation for STM32F031K6
 * @auth: James Farrelly (C24402114)
 */

#include <nucleo_f031k6/adc.h>
#include <nucleo_f031k6/common.h>

void init_nucleo_f031k6_adc(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_ADCEN;

    /* the ADC's default clock is the 14 MHz internal oscillator */
    RCC->CR2 |= RCC_CR2_HSI14ON;
    while (!(RCC->CR2 & RCC_CR2_HSI14RDY));

    ADC1->CR = ADC_CR_ADCAL;              /* calibrate while disabled */
    while (ADC1->CR & ADC_CR_ADCAL);

    ADC->CCR |= ADC_CCR_VREFEN;           /* enable internal reference */
    ADC1->CHSELR = ADC_CHSELR_CHSEL17;    /* channel 17 = VREFINT */

    /* ADEN may be ignored just after calibration, so retry until ready */
    do {
        ADC1->CR |= ADC_CR_ADEN;
    } while (!(ADC1->ISR & ADC_ISR_ADRDY));
}

uint32_t read_nucleo_f031k6_adc(void)
{
    ADC1->CR |= ADC_CR_ADSTART;
    while (!(ADC1->ISR & ADC_ISR_EOC));   /* wait for the result */

    return ADC1->DR;                      /* reading DR clears EOC */
}