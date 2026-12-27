/**
 * @file: nucleo_f031k6/serial.h
 * @desc: UART serial communication interface for debug output
 * @auth: James Farrelly (C24402114)
 */

#ifndef NUCLEO_F031K6_SERIAL_H_
#define NUCLEO_F031K6_SERIAL_H_

#include <stdlib.h>

/**
 * Initializes serial communication.
 */
void init_nucleo_f031k6_serial(void);

/**
 * Writes a formatted output to the serial port.
 *
 * @param format The format string.
 * @param ... The varags
 */
size_t nucleo_f031k6_printf(const char* format, ...);

#endif
