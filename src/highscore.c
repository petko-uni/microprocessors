#include <stm32f031x6.h>

#include <highscore.h>

#define HIGHSCORE_ADDR 0x08007C00u /* last page of the 32 KB flash */

/* [0] = score, [1] = its complement, so blank or partial data is ignored */
#define STORED ((volatile uint16_t *)HIGHSCORE_ADDR)

uint16_t highscore_get(void) {
  uint16_t score = STORED[0];

  return STORED[1] == (uint16_t)~score ? score : 0;
}

static void s_flash_wait(void) {
  while (FLASH->SR & FLASH_SR_BSY)
    ;
}

static void s_flash_write16(volatile uint16_t *addr, uint16_t value) {
  *addr = value;
  s_flash_wait();
}

void highscore_submit(uint16_t score) {
  if (score <= highscore_get())
    return;

  s_flash_wait();

  if (FLASH->CR & FLASH_CR_LOCK) {
    FLASH->KEYR = FLASH_KEY1; /* unlock sequence */
    FLASH->KEYR = FLASH_KEY2;
  }

  /* erase the page */
  FLASH->CR |= FLASH_CR_PER;
  FLASH->AR = HIGHSCORE_ADDR;
  FLASH->CR |= FLASH_CR_STRT;
  s_flash_wait();
  FLASH->CR &= ~FLASH_CR_PER;

  /* program the new value, one half-word at a time */
  FLASH->CR |= FLASH_CR_PG;
  s_flash_write16(&STORED[0], score);
  s_flash_write16(&STORED[1], (uint16_t)~score);
  FLASH->CR &= ~FLASH_CR_PG;

  FLASH->CR |= FLASH_CR_LOCK;
}