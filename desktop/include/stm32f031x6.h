/**
 * @file: desktop/include/stm32f031x6.h
 * @desc: Stands in for the STM32 register header when building for a computer
 *
 * Shared code only needs the names below. Writes to RCC go nowhere.
 */

#ifndef DESKTOP_STM32F031X6_H_
#define DESKTOP_STM32F031X6_H_

#include <stddef.h>
#include <stdint.h>

typedef struct {
  uint32_t unused;
} GPIO_TypeDef;

typedef struct {
  volatile uint32_t AHBENR;
} RCC_TypeDef;

extern RCC_TypeDef desktop_rcc;

#define RCC (&desktop_rcc)
#define RCC_AHBENR_GPIOAEN 0u
#define RCC_AHBENR_GPIOBEN 0u

/* the music is moved on from the delay loop here, so nothing to guard */
static inline void __disable_irq(void) {}
static inline void __enable_irq(void) {}

#endif // !DESKTOP_STM32F031X6_H_
