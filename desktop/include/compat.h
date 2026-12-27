/**
 * @file: desktop/include/compat.h
 * @desc: Functions the board's C library has that a computer's may not
 */

#ifndef DESKTOP_COMPAT_H_
#define DESKTOP_COMPAT_H_

#include <stdlib.h>

#ifndef _WIN32 /* Windows already has it */
char *itoa(int value, char *buffer, int base); /* base 10 only */
#endif

#endif // !DESKTOP_COMPAT_H_
