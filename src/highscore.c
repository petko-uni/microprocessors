#include <stm32f031x6.h>

#include <highscore.h>

#define HIGHSCORE_ADDR 0x08007C00u /* last page of the 32 KB flash */

/*
 * Two values, each followed by its complement, so blank or partial data is
 * ignored: [0] score, [2] floor.
 */
#define STORED ((volatile uint16_t *)HIGHSCORE_ADDR)

static uint16_t s_read(uint8_t at) {
  uint16_t value = STORED[at];

  return STORED[at + 1] == (uint16_t)~value ? value : 0;
}

uint16_t highscore_get(void) { return s_read(0); }

uint16_t highscore_floor(void) { return s_read(2); }

static void s_flash_wait(void) {
  while (FLASH->SR & FLASH_SR_BSY)
    ;
}

static void s_flash_write16(volatile uint16_t *addr, uint16_t value) {
  *addr = value;
  s_flash_wait();
}

void highscore_submit(uint16_t score, uint16_t floor) {
  uint16_t best = highscore_get(), deepest = highscore_floor();
  if (score <= best && floor <= deepest)
    return;

  /* the page is erased as a whole, so both are written again */
  if (score < best)
    score = best;
  if (floor < deepest)
    floor = deepest;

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
  s_flash_write16(&STORED[2], floor);
  s_flash_write16(&STORED[3], (uint16_t)~floor);
  FLASH->CR &= ~FLASH_CR_PG;

  FLASH->CR |= FLASH_CR_LOCK;
}