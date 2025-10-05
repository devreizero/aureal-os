#include <stddef.h>
#include "debug/logger.h"
#include "logger/serial.h"

void kdprintz(volatile const char *string) {
    serialPrintStringz(string);
}

void kdprintn(volatile const char *string, size_t n) {
    serialPrintStringn(string, n);
}

void kdprintln(volatile const char *string) {
    serialPrintStringz(string);
    serialPrintChar('\r');
    serialPrintChar('\n');
}

void kdprintint(volatile size_t number) {
    serialPrintInteger(number);
}

void kdprinthex(volatile size_t number) {
    serialPrintHex(number);
}

void kdprintchar(volatile char character) {
    serialPrintChar(character);
}