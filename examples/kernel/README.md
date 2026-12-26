# Craft Linux-Compatible MicroVM Kernel

A freestanding x86_64 Linux-ABI-compatible OS kernel written **100% in Craft + inline assembly** (`examples/kernel/src/*.craft`), designed to run as a KVM sandbox under **Firecracker** or **QEMU `microvm`**.

## Features

- **Dual MicroVM Boot (`src/boot.craft`, `kernel.ld`)**:
  - **Firecracker 64-bit Direct ELF boot** (`e_entry = _start64` at `0x100000`, parses Linux `boot_params` e820, cmdline, initrd).
  - **PVH 32-bit boot** (`PT_NOTE` `XEN_ELFNOTE_PHYS32_ENTRY = _start32`, parses `hvm_start_info` for QEMU `microvm` and Firecracker PVH).
  - High-half kernel (`0xFFFFFFFF80000000`) + 4 GiB direct physical map (`0xFFFF888000000000`), leaving the full standard Linux lower half (`0x0000000000000000..0x00007FFFFFFFFFFF`) unobstructed for user binaries.
- **x86_64 CPU & Protection (`src/cpu.craft`, `src/serial.craft`)**:
  - Ring-0 / Ring-3 GDT + 64-bit TSS (`RSP0`), IDT (CPU exceptions + IRQ stubs), SSE/FXSR enablement, COM1 (`0x3F8`) serial console, clean VM exit (i8042 reset for Firecracker, triple-fault reset for QEMU `microvm -no-reboot`), and freestanding Craft runtime trap/bounds hooks.
- **Memory Management (`src/mem.craft`)**:
  - 4 KiB physical frame bitmap allocator, 4-level x86_64 page tables (`PML4 -> PDPT -> PD -> PT`), per-process user address spaces (`vmm_new_user_pml4`, `vmm_clone_user` deep copy for `fork`, `vmm_free_user`), and kernel heap (`kmalloc`/`kzalloc`/`kfree`).
- **Host Filesystem Access (`src/virtio_blk.craft`, `src/ext2.craft`, `src/initramfs.craft`, `src/vfs.craft`)**:
  - **VirtIO-MMIO** (v1 legacy & v2 modern) `virtio-blk` driver discovering devices via Firecracker's `virtio_mmio.device=...` cmdline or standard MMIO slots.
  - Read/write **ext2** filesystem (1024/2048/4096-byte blocks, direct + single/double indirect blocks, create/write/truncate/mkdir/unlink/`getdents64`).
  - **initramfs** (`cpio` `newc`) parser + `/dev/{console,null,zero}` + refcounted open-file table and anonymous pipes.
- **Multi-Process Linux x86_64 ABI (`src/elf.craft`, `src/proc.craft`, `src/syscall.craft`)**:
  - Static **ELF64** loader (`PT_LOAD` with W^X page flags, standard Linux initial stack with `argc`/`argv`/`envp`/`auxv`).
  - `SYSCALL`/`SYSRET` MSR entry (`LSTAR`, `STAR`, `SFMASK`, `swapgs`).
  - Multi-process scheduler with inline-asm context switching, `fork`/`vfork`/`clone`, `execve`, `wait4`, `exit`/`exit_group`, `pipe`/`pipe2`, `dup`/`dup2`/`dup3`, `brk`, `mmap`/`munmap`, `arch_prctl` (`ARCH_SET_FS`), `read`/`write`/`readv`/`writev`/`pread64`/`pwrite64`, `open`/`openat`/`close`/`lseek`/`stat`/`fstat`/`newfstatat`/`ftruncate`/`mkdir`/`mkdirat`/`unlink`/`unlinkat`/`getdents64`/`getcwd`/`chdir`/`uname`/`clock_gettime`/`getrandom`.

## Build & Test

```sh
# Build build/vmlinux (100% Craft + inline asm)
sh examples/kernel/build.sh

# Build static Linux userland tests, ext2 image, boot on QEMU microvm, and verify
sh examples/kernel/test.sh

# Run interactively under QEMU microvm (uses /dev/kvm when available)
sh examples/kernel/run-qemu.sh

# Run under Firecracker (requires `firecracker` binary and /dev/kvm)
sh examples/kernel/run-firecracker.sh
```
