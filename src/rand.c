/**
 * @file: rand.c
 * @desc: Pseudo-random number generator implementation
 * @auth: James Farrelly (C24402114)
 */

#include <stddef.h>

#include <rand.h>
#include <debug.h>
#include <nucleo_f031k6/adc.h>
#include <nucleo_f031k6/common.h>

#define SEED_FALLBACK 0x2545F491u   /* any non-zero value */

static uint32_t s_rand_seed = SEED_FALLBACK;

void init_rand(void)
{
    DBG_TRACE("Initializing random number generator...");
    init_nucleo_f031k6_adc();

    uint32_t seed = 0;

    /* rotate and XOR, so the noisy low bits of each reading are spread out */
    for (uint8_t i = 0; i < 32; i++)
        seed = ((seed << 5) | (seed >> 27)) ^ read_nucleo_f031k6_adc();

    /* xorshift gets stuck if the state is zero */
    s_rand_seed = seed ? seed : SEED_FALLBACK;

    DBG_TRACE("Random seed initialized: %lu", s_rand_seed);
}

static uint32_t s_prbs(void)
{
    uint32_t x = s_rand_seed;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    return s_rand_seed = x;
}

uint32_t sys_rand(uint32_t lo, uint32_t hi)   /* range is [lo, hi) */
{
    if (hi <= lo) return lo;   /* avoids dividing by zero */

    return lo + s_prbs() % (hi - lo);
}

bool rand_chance(uint8_t percent)
{
    if (percent == 0)
        return false;
    if (percent >= 100)
        return true;

    /* Generate a number in [0, 99] and compare to percent */
    uint32_t r = sys_rand(0, 100);
    return r < percent; 
}
