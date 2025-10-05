void hang(void) {
    for(;;) __asm__ volatile ("hlt");
}