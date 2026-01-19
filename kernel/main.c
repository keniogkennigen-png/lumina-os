/*
 * LuminaOS Kernel Entry Point
 * Higher-half kernel initialization
 */

#include <stddef.h>
#include <stdint.h>
#include "kernel/arch/x86_64/cpu_bits.h"
#include "kernel/drivers/vga.h"
#include "kernel/mm/paging.h"
#include "kernel/sched/scheduler.h"

/* Boot parameters from Limine bootloader */
extern uint64_t boot_framebuffer;
extern uint64_t boot_memmap;
extern uint64_t boot_rsdp;
extern uint64_t boot_smp;
extern uint64_t boot_kernel_address;

/* Kernel memory layout */
extern uint8_t _kernel_start;
extern uint8_t _kernel_end;
extern uint8_t _bss_start;
extern uint8_t _bss_end;

/*
 * Early kernel initialization
 * Called from boot.S after paging is enabled
 */
void kmain(void) {
    /* Clear BSS section */
    uint8_t *bss_start = &_bss_start;
    uint8_t *bss_end = &_bss_end;
    size_t bss_size = bss_end - bss_start;

    /* Initialize BSS to zero */
    for (size_t i = 0; i < bss_size; i++) {
        bss_start[i] = 0;
    }

    /* Initialize VGA text mode output */
    vga_initialize();
    vga_clear_screen(VGA_COLOR_BLACK);
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);

    /* Display boot message */
    vga_write_string("LuminaOS 1.0.0 - Initializing...\n\n");

    /* Initialize memory management */
    vga_write_string("[OK] Initializing memory management... ");
    if (mm_initialize()) {
        vga_write_string("FAILED\n");
        halt();
    }
    vga_write_string("OK\n");

    /* Initialize interrupt descriptor table */
    vga_write_string("[OK] Initializing interrupts... ");
    idt_init();
    vga_write_string("OK\n");

    /* Initialize scheduler */
    vga_write_string("[OK] Initializing scheduler... ");
    scheduler_init();
    vga_write_string("OK\n");

    /* Initialize device drivers */
    vga_write_string("[OK] Initializing device drivers... ");
    drivers_init();
    vga_write_string("OK\n");

    /* Initialize filesystem */
    vga_write_string("[OK] Initializing filesystem... ");
    vfs_init();
    vga_write_string("OK\n");

    /* Initialize desktop environment */
    vga_write_string("[OK] Initializing desktop environment... ");
    desktop_init();
    vga_write_string("OK\n");

    /* Boot complete */
    vga_write_string("\n========================================\n");
    vga_write_string("  LuminaOS 1.0.0 booted successfully!\n");
    vga_write_string("========================================\n\n");

    /* Start the scheduler - this will never return */
    scheduler_start();
}

/*
 * Halt the system
 */
void halt(void) {
    vga_write_string("\nSYSTEM HALTED. Press any key to reboot.\n");
    for (;;) {
        hlt();
    }
}

/*
 * Panic handler
 */
void panic(const char *message) {
    vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    vga_write_string("\nKERNEL PANIC: ");
    vga_write_string(message);
    vga_write_string("\n");
    halt();
}

/*
 * Assertion handler
 */
void assert_failed(const char *file, unsigned int line, const char *expr) {
    vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    vga_write_string("\nASSERTION FAILED: ");
    vga_write_string(expr);
    vga_write_string("\nFile: ");
    vga_write_string(file);
    vga_write_string("\nLine: ");
    vga_write_unsigned(line, 10);
    vga_write_string("\n");
    halt();
}
