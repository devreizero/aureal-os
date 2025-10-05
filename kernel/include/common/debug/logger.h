#ifndef DEBUG_LOGGER_H
#define DEBUG_LOGGER_H

#include <stddef.h>

void kdprintz(volatile const char *string);
void kdprintn(volatile const char *string, size_t n);
void kdprintln(volatile const char *string);
void kdprintint(volatile size_t number);
void kdprinthex(volatile size_t number);
void kdprintchar(volatile char character);

#endif