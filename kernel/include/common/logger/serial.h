#ifndef SERIAL_LOGGER_H
#define SERIAL_LOGGER_H

#include <stddef.h>
#include <stdint.h>

void initSerialLogger(uint16_t baudDivisor);
void serialPrintStringz(volatile const char *string);
void serialPrintStringn(volatile const char *string, size_t n);
void serialPrintInteger(volatile size_t number);
void serialPrintHex(volatile size_t number);
void serialPrintChar(volatile char character);

#endif