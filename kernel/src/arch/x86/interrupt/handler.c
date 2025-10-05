#include <stddef.h>
#include <stdint.h>

#include "logger/serial.h"
#include "portability/hang.h"
#include "x86/interrupt/interrupt-frame.h"

void (*interruptHandlers[256])(struct InterruptFrame *frame);

void registerInterruptHandler(uint8_t interrupt, void (*handler)(struct InterruptFrame *frame)) {
    interruptHandlers[interrupt] = handler;
}

void exceptionHandler(struct InterruptFrame *frame) {
	static int isDead = 0;
	uint64_t cr2, rsp;
	__asm__ volatile ("mov %%cr2, %0" : "=r"(cr2));
	__asm__ volatile ("mov %%rsp, %0" : "=r"(rsp));

	switch (frame->intNo) {
		case 14:
			serialPrintStringz("Page Fault Occured\r\n");

			if (frame->errCode & 1) {
				serialPrintStringz("Trying to access a page without the proper permission.\r\n");
			} else {
				serialPrintStringz("Trying to access unmapped address.\r\n");
			}
			if (frame->errCode & 2) {
				serialPrintStringz("Caused by a write");
			} else {
				serialPrintStringz("Caused by a read");
			}
			serialPrintStringz(" to the address.\r\n");
			if (frame->errCode & 4) {
				serialPrintStringz("The access came from userland or supervisor\r\n");
			} else {
				serialPrintStringz("The access came from kernel\r\n");
			}
			if (frame->errCode & 8) {
				serialPrintStringz("RSVD: Fault caused by reserved bit set in a page-structure entry\r\n");
			}
			if (frame->errCode & 16) {
				serialPrintStringz("I/D : Instruction fetch (only on some CPUs with NX/execute-disable)\r\n");
			}

			serialPrintStringz("CR2: Accessed Address    : ");
			serialPrintHex(cr2);
			serialPrintStringz("\r\nRIP: Accessor Instruction: ");
			serialPrintHex(frame->rip);
			serialPrintStringz("\r\nRSP: Stack Pointer       : ");
			serialPrintHex(rsp);
			serialPrintStringz("\r\n");
			
			if(!isDead) {
				serialPrintStringz("\r\n\ndead :(\r\n");
				isDead = 1;
			}
			
			hang();
			break;
	}
}

void irqHandler(struct InterruptFrame *frame) {
	if (interruptHandlers[frame->intNo] != NULL) {
		interruptHandlers[frame->intNo](frame);
	}
}