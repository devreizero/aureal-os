#include "logger/serial.h"
#include "x86/io/port.h"

#define COM1_BASE_PORT 0x3F8

void initSerialLogger(uint16_t baudDivisor) {
        // Disable UART interrupts during initialization to prevent unexpected behavior.
    outb(COM1_BASE_PORT + 1, 0x00);                 // Disable all interrupts

    // Set baud rate by enabling Divisor Latch Access Bit (DLAB) in LCR (COM1_BASE_PORT + 3)
    // This gives access to Divisor Latch Low (DLL) and High (DLM) registers
    // Divisor = UART_CLOCK / baud_rate (UART_CLOCK typically 115200 Hz)
    // Example: for 9600 baud, divisor = 115200 / 9600 = 12
    outb(COM1_BASE_PORT + 3, 0x80);                                     // Enable DLAB
    outb(COM1_BASE_PORT + 0, (uint8_t)(baudDivisor & 0xFF));            // DLL low byte
    outb(COM1_BASE_PORT + 1, (uint8_t)((baudDivisor >> 8) & 0xFF));     // DLM high byte

    // Disable DLAB and configure 8 data bits, no parity, 1 stop bit.
    outb(COM1_BASE_PORT + 3, 0x03);

    // Configure FIFO: enable, clear, and set 14-byte threshold.
    // Enabling and clearing them with a threshold can improve performance.
    outb(COM1_BASE_PORT + 2, 0xC7);

    // Configure Modem Control: set RTS/DTR and enable UART interrupts.
    outb(COM1_BASE_PORT + 4, 0x0B);
}

void serialPrintStringz(volatile const char *string) {
    const char *s = (const char *) string - 1;
    while (*++s) {
        serialPrintChar(*s);
    }
}
void serialPrintStringn(volatile const char *string, size_t n) {
    // Log even past null bytes, we must believe in `length`.
    for (uint16_t i = 0; i < n; i++) {
        serialPrintChar(string[i]);
    }
}
void serialPrintInteger(volatile size_t number) {
    char buffer[20]; // Enough for 64-bit decimal (max 20 digits)
    int i = 0;

    if (number == 0) {
        serialPrintChar('0');
        return;
    }

    // Convert number to string in reverse order
    while (number > 0) {
        buffer[i++] = '0' + (number % 10);
        number /= 10;
    }

    // Print digits in correct order
    for (int j = i - 1; j >= 0; j--) {
        serialPrintChar(buffer[j]);
    }
}
void serialPrintHex(volatile size_t number) {
    char buf[16];
    const char *hex = "0123456789ABCDEF";

    for (int i = 15; i >= 0; i--) {
        buf[i] = hex[number & 0xF];
        number >>= 4;
    }

    serialPrintStringz("0x");
    serialPrintStringn(buf, 16);
}

void serialPrintChar(volatile char character) {
    // Wait until the Transmitter Holding Register (THR) is empty (THRE bit in LSR).
    while (!((inb(COM1_BASE_PORT + 5)) & 0x20));
    outb(COM1_BASE_PORT, character); // Write the character to the Data Register (COM1_BASE_PORT).
}