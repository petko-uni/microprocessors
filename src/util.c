/**
 * @file: util.c
 * @desc: Utility functions - collision detection and game frame counter
 * @auth: James Farrelly (C24402114)
 */

#include <util.h>

bool rect_intersects_rect(uint8_t x1, uint8_t y1, uint8_t w1, uint8_t h1,
                          uint8_t x2, uint8_t y2, uint8_t w2, uint8_t h2)
{
    /* <= so that rectangles which only sit side by side don't count */
    return !(x1 + w1 <= x2 || x2 + w2 <= x1 || y1 + h1 <= y2 || y2 + h2 <= y1);
}

static int s_clamp(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

bool rect_intersects_circle(uint8_t rect_x, uint8_t rect_y,
                            uint8_t rect_w, uint8_t rect_h,
                            uint8_t circle_x, uint8_t circle_y,
                            uint8_t circle_r)
{
    /* distance from the circle's centre to the nearest pixel of the rectangle */
    int dx = circle_x - s_clamp(circle_x, rect_x, rect_x + rect_w - 1);
    int dy = circle_y - s_clamp(circle_y, rect_y, rect_y + rect_h - 1);

    return dx * dx + dy * dy <= circle_r * circle_r;
}

uint8_t strlen_custom(const char *s)
{
    uint8_t c = 0;

    while (*s++)
        c++;

    return c;
}

uint8_t digit_count(uint16_t n)
{
    uint8_t digits = 1;

    while (n >= 10)
    {
        n /= 10;
        digits++;
    }

    return digits;
}