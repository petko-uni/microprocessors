#ifndef IMAGES_DATA_H_
#define IMAGES_DATA_H_

/* Sprites are defined in code and packed by the compiler: 4 bits per pixel */

#include <stdint.h>

/* 8-bit RGB to the display format (byte-swapped BGR565) */
#define RGB565(r, g, b) ((((b) >> 3) << 11) | (((g) >> 2) << 5) | ((r) >> 3))
#define RGB(r, g, b) (uint16_t)((RGB565(r, g, b) << 8) | (RGB565(r, g, b) >> 8))

static const uint16_t IMG_palette[] = {
    0x0000,
    RGB( 52,  30,  36), /* O */
    RGB(150,  82,  40), /* H */
    RGB(196, 124,  60), /* h */
    RGB(244, 190, 148), /* S */
    RGB( 40,  32,  60), /* E */
    RGB( 52, 110, 200), /* T */
    RGB( 34,  74, 148), /* t */
    RGB(240, 196,  60), /* B */
    RGB(122,  82,  58), /* L */
    RGB(168,  74,  52), /* BRICK */
    RGB( 52,  40,  44), /* MORT  */
    RGB(214, 118,  80), /* LIGHT */
    RGB(112,  46,  40)  /* DARK  */
};

/*
 * Letters used to draw the sprites (palette indices):
 *   _ black background   O outline       H hair      h hair highlight
 *   S skin               E eyes          T tunic     t tunic shade
 *   B buckle             L leather (belt and boots)
 */
#define _  0
#define O  1
#define H  2
#define h  3
#define S  4
#define E  5
#define T  6
#define t  7
#define B  8
#define L  9
#define BRICK 10
#define MORT  11
#define LIGHT 12
#define DARK  13

/* 12 character pixels -> 6 bytes, left pixel in the high nibble */
#define PIXEL_PAIR(l, r) (uint8_t)(((l) << 4) | (r))
#define ROW(p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11) \
    PIXEL_PAIR(p0, p1), PIXEL_PAIR(p2, p3), PIXEL_PAIR(p4, p5), PIXEL_PAIR(p6, p7), PIXEL_PAIR(p8, p9), PIXEL_PAIR(p10, p11)

/*
 * A 42 pixel row of 14 pixel bricks. o shifts the bricks along, l/f/r are the
 * left edge, face and right edge, and k is the position of a dark speck.
 */
#define BP(x, o) (((x) + (o)) % 14)
#define PX(x, o, l, f, r, k) \
    (BP(x, o) == 0 ? MORT : BP(x, o) == 1 ? (l) : BP(x, o) == 13 ? (r) : \
     BP(x, o) == (k) ? DARK : (f))
#define BB(i, ...) PIXEL_PAIR(PX(2 * (i), __VA_ARGS__), PX(2 * (i) + 1, __VA_ARGS__))
#define WALL_ROW(...) \
    BB(0, __VA_ARGS__), BB(1, __VA_ARGS__), BB(2, __VA_ARGS__), BB(3, __VA_ARGS__), \
    BB(4, __VA_ARGS__), BB(5, __VA_ARGS__), BB(6, __VA_ARGS__), BB(7, __VA_ARGS__), \
    BB(8, __VA_ARGS__), BB(9, __VA_ARGS__), BB(10, __VA_ARGS__), BB(11, __VA_ARGS__), \
    BB(12, __VA_ARGS__), BB(13, __VA_ARGS__), BB(14, __VA_ARGS__), BB(15, __VA_ARGS__), \
    BB(16, __VA_ARGS__), BB(17, __VA_ARGS__), BB(18, __VA_ARGS__), BB(19, __VA_ARGS__), \
    BB(20, __VA_ARGS__)
#define M7 PIXEL_PAIR(MORT, MORT), PIXEL_PAIR(MORT, MORT), PIXEL_PAIR(MORT, MORT), PIXEL_PAIR(MORT, MORT), \
           PIXEL_PAIR(MORT, MORT), PIXEL_PAIR(MORT, MORT), PIXEL_PAIR(MORT, MORT)
#define MORTAR_ROW M7, M7, M7

/* the five rows that make up one course of bricks */
#define BRICK_ROWS(o) \
    WALL_ROW(o, LIGHT, LIGHT, BRICK, 99), /* lit top edge    */ \
    WALL_ROW(o, LIGHT, BRICK, DARK, 99),  /* face            */ \
    WALL_ROW(o, LIGHT, BRICK, DARK, 5),   /* face with speck */ \
    WALL_ROW(o, LIGHT, BRICK, DARK, 10),  /* face with speck */ \
    WALL_ROW(o, BRICK, DARK, DARK, 99)    /* bottom shadow   */

/* each unique row is stored once; sprites refer to rows by number */
static const uint8_t IMG_pool[] = {
    /* character rows */
    ROW(_,_,_,O,O,O,O,O,O,_,_,_), /*  0 */
    ROW(_,_,O,H,H,H,H,H,H,O,_,_), /*  1 */
    ROW(_,O,H,h,h,H,H,h,h,H,O,_), /*  2 */
    ROW(_,O,H,H,H,H,H,H,H,H,O,_), /*  3 */
    ROW(_,O,H,S,S,S,S,S,S,H,O,_), /*  4 */
    ROW(_,O,S,E,S,S,S,S,E,S,O,_), /*  5 */
    ROW(_,O,S,S,S,S,S,S,S,S,O,_), /*  6 */
    ROW(_,_,O,S,S,S,S,S,S,O,_,_), /*  7 */
    ROW(_,O,T,T,t,t,t,t,T,T,O,_), /*  8 */
    ROW(O,T,O,T,T,T,T,T,T,O,T,O), /*  9 */
    ROW(O,S,O,L,L,B,B,L,L,O,S,O), /* 10 */
    ROW(_,O,O,T,T,T,T,T,T,O,O,_), /* 11 */
    ROW(_,_,O,L,L,O,O,L,L,O,_,_), /* 12 */
    ROW(_,_,O,O,O,O,O,O,O,O,_,_), /* 13 */
    ROW(O,T,O,T,T,T,T,T,T,O,S,O), /* 14 */
    ROW(O,S,O,L,L,B,B,L,L,O,O,_), /* 15 */
    ROW(_,O,O,T,T,T,T,T,T,O,_,_), /* 16 */
    ROW(_,_,O,L,L,O,O,O,O,O,_,_), /* 17 */
    ROW(_,_,O,O,O,O,_,_,_,_,_,_), /* 18 */
    ROW(_,O,O,H,H,H,H,H,H,O,O,_), /* 19 */
    ROW(_,_,O,O,S,S,S,S,O,O,_,_), /* 20 */
    ROW(_,O,T,T,T,T,T,T,T,T,O,_), /* 21 */
    ROW(O,S,O,L,L,L,L,L,L,O,S,O), /* 22 */
    ROW(O,S,O,L,L,L,L,L,L,O,O,_), /* 23 */
    ROW(_,_,_,O,O,O,O,O,_,_,_,_), /* 24 */
    ROW(_,_,O,H,H,H,H,H,O,_,_,_), /* 25 */
    ROW(_,O,H,H,h,h,H,H,H,O,_,_), /* 26 */
    ROW(_,O,H,H,H,H,H,H,H,O,_,_), /* 27 */
    ROW(_,O,H,H,H,H,S,S,S,O,_,_), /* 28 */
    ROW(_,O,H,H,S,S,S,E,S,O,_,_), /* 29 */
    ROW(_,O,H,S,S,S,S,S,S,O,_,_), /* 30 */
    ROW(_,_,O,O,S,S,S,S,O,_,_,_), /* 31 */
    ROW(_,_,O,T,T,T,T,O,_,_,_,_), /* 32 */
    ROW(_,_,O,T,t,t,T,T,O,_,_,_), /* 33 */
    ROW(_,_,O,L,L,S,S,B,O,_,_,_), /* 34 */
    ROW(_,_,O,T,T,T,T,T,O,_,_,_), /* 35 */
    ROW(_,_,_,O,L,L,L,O,_,_,_,_), /* 36 */
    ROW(_,_,O,L,L,L,L,S,S,O,_,_), /* 37 */
    ROW(_,O,L,L,O,O,O,L,L,O,_,_), /* 38 */
    ROW(O,L,L,O,_,_,_,O,L,L,O,_), /* 39 */
    ROW(O,O,O,_,_,_,_,_,O,O,O,_), /* 40 */

    /* wall rows */
    MORTAR_ROW,      /* wall row 0 */
    BRICK_ROWS(0),   /* wall rows 1-5 */
    BRICK_ROWS(7)    /* wall rows 6-10: offset by half a brick */
};

#define R(n) ((n) * 6) /* offset of character row n */

#define IMG_char_front_width  (12)
#define IMG_char_front_height (16)
static const uint16_t IMG_char_front_rows[] = {
    R(0), R(1), R(2), R(3), R(4), R(5), R(6), R(7), R(8), R(9), R(9), R(10), R(11), R(12), R(12), R(13)};

#define IMG_char_front_mov_width  (12)
#define IMG_char_front_mov_height (16)
static const uint16_t IMG_char_front_mov_rows[] = {
    R(0), R(1), R(2), R(3), R(4), R(5), R(6), R(7), R(8), R(9), R(14), R(15), R(16), R(12), R(17), R(18)};

#define IMG_char_back_width  (12)
#define IMG_char_back_height (16)
static const uint16_t IMG_char_back_rows[] = {
    R(0), R(1), R(2), R(3), R(3), R(3), R(19), R(20), R(21), R(9), R(9), R(22), R(11), R(12), R(12), R(13)};

#define IMG_char_back_mov_width  (12)
#define IMG_char_back_mov_height (16)
static const uint16_t IMG_char_back_mov_rows[] = {
    R(0), R(1), R(2), R(3), R(3), R(3), R(19), R(20), R(21), R(9), R(14), R(23), R(16), R(12), R(17), R(18)};

#define IMG_char_right_width  (12)
#define IMG_char_right_height (16)
static const uint16_t IMG_char_right_rows[] = {
    R(24), R(25), R(26), R(27), R(28), R(29), R(30), R(31), R(32), R(33), R(33), R(34), R(35), R(36), R(36), R(24)};

#define IMG_char_right_mov_width  (12)
#define IMG_char_right_mov_height (16)
static const uint16_t IMG_char_right_mov_rows[] = {
    R(24), R(25), R(26), R(27), R(28), R(29), R(30), R(31), R(32), R(33), R(33), R(37), R(35), R(38), R(39), R(40)};


#define W(n) (246 + (n) * 21) /* offset of wall row n */

/* one course: top, face, speck, speck, face, shadow, mortar */
#define COURSE_A W(1), W(2), W(3), W(4), W(2), W(5), W(0)
#define COURSE_B W(6), W(7), W(8), W(9), W(7), W(10), W(0)

#define IMG_wall_width  (42)
#define IMG_wall_height (42)
static const uint16_t IMG_wall_rows[] = {
    COURSE_A, COURSE_B, COURSE_A, COURSE_B, COURSE_A, COURSE_B
};

#undef _
#undef O
#undef H
#undef h
#undef S
#undef E
#undef T
#undef t
#undef B
#undef L
#undef BRICK
#undef MORT
#undef ROW
#undef R
#undef PX
#undef PIXEL_PAIR
#undef WALL_ROW
#undef MORTAR_ROW
#undef RGB
#undef RGB565
#undef W
#undef COURSE_A
#undef COURSE_B
#undef BRICK_ROWS
#undef BP
#undef LIGHT
#undef DARK
#undef BB
#undef M7

static inline uint16_t IMG_pixel(const uint16_t *rows, int x, int y)
{
    uint8_t b = IMG_pool[rows[y] + x / 2];
    return IMG_palette[(x & 1) ? (b & 0x0F) : (b >> 4)];
}

#endif // IMAGES_DATA_H_