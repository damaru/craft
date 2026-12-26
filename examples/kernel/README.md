# Craft Linux-Compatible MicroVM Kernel

A freestanding x86_64 Linux-ABI-compatible OS kernel written **100% in Craft + inline assembly** (`examples/kernel/src/*.craft`), running under **Firecracker** and **QEMU `microvm`** (KVM).

## Capabilities

- **Dual MicroVM Boot** ([boot.craft](src/boot.craft), [kernel.ld](kernel.ld)):
  - **Firecracker 64-bit Direct ELF** (`_start64` / `boot_params`) and **PVH 32-bit** (`XEN_ELFNOTE_PHYS32_ENTRY` -> `_start32` / `hvm_start_info`).
  - High-half kernel (`0xFFFFFFFF80000000`) + 4 GiB direct physmap (`0xFFFF888000000000`), leaving the entire Linux lower half unobstructed for userland binaries.
- **CPU, Memory & Protection** ([cpu.craft](src/cpu.craft), [serial.craft](src/serial.craft), [mem.craft](src/mem.craft)):
  - Ring-0/Ring-3 GDT + 64-bit TSS, IDT, SSE/FXSR, COM1 serial TTY (canonical + raw `termios2` / `TCGETS2` / `TCSETSW2` / `pselect6`), 4-level paging (`vmm_clone_user`, `vmm_protect_page`, `uaccess_valid`), physical frame allocator, and kernel heap.
- **Multi-Mount VFS & Host Filesystems** ([virtio_blk.craft](src/virtio_blk.craft), [virtio_9p.craft](src/virtio_9p.craft), [ext2.craft](src/ext2.craft), [initramfs.craft](src/initramfs.craft), [vfs.craft](src/vfs.craft)):
  - **VirtIO-MMIO `virtio-9p`** (9P2000.L): mount live host directories directly as `/` or arbitrary `--mount` bind mounts (`ro` / `rw` with `-EROFS` enforcement).
  - **VirtIO-MMIO `virtio-blk`** (v1 legacy & v2 modern, Firecracker-verified) + read/write **ext2** + `cpio newc` **initramfs** + `/dev/{console,null,zero,urandom}`.
- **Dynamic Linux Userland, Multi-Process & Multi-Threading** ([elf.craft](src/elf.craft), [proc.craft](src/proc.craft), [syscall.craft](src/syscall.craft)):
  - Static & dynamic (`PT_INTERP` -> `ld-linux-x86-64.so.2`) ELF64 loader running real host `/usr/bin/bash` + glibc + coreutils.
  - `fork`/`vfork`, shared-VM `clone` threads (`CLONE_VM | CLONE_THREAD | CLONE_SETTLS | CLONE_CHILD_CLEARTID`), `futex` (`FUTEX_WAIT`/`FUTEX_WAKE`), `execve`, `wait4`, `pipe2`, `eventfd2`, `memfd_create`, `splice`/`sendfile`/`copy_file_range`, `/proc/self/exe`.
- **Networking** ([virtio_net.craft](src/virtio_net.craft), [net.craft](src/net.craft)):
  - VirtIO-MMIO `virtio-net` driver (RX/TX virtqueues) + Ethernet, ARP, IPv4, ICMP Echo Reply, UDP, TCP, loopback `127.0.0.1`, and `AF_INET` + `AF_UNIX` BSD sockets (`socket`, `socketpair`, `bind`, `listen`, `accept`/`accept4`, `connect`, `sendto`/`recvfrom`, `getsockname`/`getpeername`, `setsockopt`/`getsockopt`).

## Quick Start

```sh
# 1. Interactive /usr/bin/bash from a live host folder (ro) with rw + ro bind mounts:
examples/kernel/craft-vm.sh \
  --root=examples/kernel/build/bashroot,ro \
  --mount type=bind,src=/tmp/my_data,dst=/data,rw \
  --mount type=bind,src=/tmp/ro_cfg,dst=/etc/cfg,readonly \
  --net \
  --init=/usr/bin/bash

# 2. Interactive /usr/bin/bash on Firecracker (ext2 image):
examples/kernel/run-bash.sh firecracker

# 3. Run all 5 end-to-end verification suites:
sh examples/kernel/test.sh         # static Linux x86_64 ABI + ext2 persistence
sh examples/kernel/test-bash.sh    # dynamic /usr/bin/bash + glibc + coreutils
sh examples/kernel/test-mounts.sh  # live host-dir root (ro) + rw/ro bind mounts
sh examples/kernel/test-threads.sh # glibc pthreads + futex + eventfd2 + memfd_create
sh examples/kernel/test-net.sh     # virtio-net + AF_UNIX + UDP + TCP HTTP server/client
```
