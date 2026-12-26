/* Linker script for the Craft Linux-compatible KVM / Firecracker kernel.
 *
 * Physical load base:  0x00100000 (1 MiB)
 * Kernel virtual base: 0xFFFFFFFF80000000 (-mcmodel=kernel)
 * Direct physmap base: 0xFFFF888000000000 (first 4 GiB mapped with 1 GiB/2 MiB pages)
 *
 * Supports both:
 *   - Firecracker 64-bit direct ELF boot (e_entry = _start64 at 0x00100000)
 *   - QEMU microvm / Firecracker PVH boot (PT_NOTE XEN_ELFNOTE_PHYS32_ENTRY = _start32)
 */

OUTPUT_FORMAT("elf64-x86-64")
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start64)

KERNEL_PHYS_BASE = 0x00100000;
KERNEL_VIRT_BASE = 0xFFFFFFFF80000000;

PHDRS
{
    boot PT_LOAD FLAGS(7); /* R | W | X */
    text PT_LOAD FLAGS(5); /* R | X     */
    data PT_LOAD FLAGS(6); /* R | W     */
    note PT_NOTE FLAGS(4); /* R         */
}

SECTIONS
{
    . = KERNEL_PHYS_BASE;
    _kernel_phys_start = .;

    .boot : AT(KERNEL_PHYS_BASE) {
        KEEP(*(.text.boot))
        KEEP(*(.rodata.boot))
        . = ALIGN(4096);
        KEEP(*(.data.boot))
        . = ALIGN(4096);
        KEEP(*(.bss.boot))
        . = ALIGN(4096);
    } :boot

    .note.Xen : {
        KEEP(*(.note.Xen))
    } :boot :note

    . = ALIGN(4096);
    _boot_phys_end = .;

    /* Switch to high-half virtual addresses while keeping contiguous physical LMA */
    . = KERNEL_VIRT_BASE + _boot_phys_end;

    .text ALIGN(4096) : AT(ADDR(.text) - KERNEL_VIRT_BASE) {
        *(.text .text.*)
    } :text

    .rodata ALIGN(4096) : AT(ADDR(.rodata) - KERNEL_VIRT_BASE) {
        *(.rodata .rodata.*)
    } :text

    . = ALIGN(4096);
    .data ALIGN(4096) : AT(ADDR(.data) - KERNEL_VIRT_BASE) {
        *(.data .data.*)
    } :data

    .bss ALIGN(4096) : AT(ADDR(.bss) - KERNEL_VIRT_BASE) {
        _bss_start = .;
        *(COMMON)
        *(.bss .bss.*)
        . = ALIGN(4096);
        _bss_end = .;
    } :data

    _kernel_virt_end = .;
    _kernel_phys_end = . - KERNEL_VIRT_BASE;

    /DISCARD/ : {
        *(.eh_frame*)
        *(.comment)
        *(.note.gnu.*)
        *(.note.GNU-stack)
    }
}
