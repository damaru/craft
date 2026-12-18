# libsafec runtime build and binding contract

Date: 2026-12-18. Status: normative for the runtime C tree under
`compiler/runtime/` and the `mk/runtime.mk` build fragment.  The C interface
contracts themselves are `spec/bindings.md`; this document fixes the build
layout, compiler flags, platform hook wiring, header rules and the steps for
adding a binding.

## 1. Archive layout

Every binding family builds one static archive under `$(B)/rt/`:

- families without a binding: `$(B)/rt/libsc_<family>.a` — `libsc_trap.a`,
  `libsc_platform.a`, `libsc_mem.a`;
- bound families: `$(B)/rt/libsc_<family>_<binding>.a` —
  `libsc_thread_single.a`, `libsc_os_posix.a`, `libsc_os_stdc.a` (M8 and M9 add
  `libsc_thread_posix.a`, `libsc_thread_c11.a`, `libsc_gc_boehm.a`,
  `libsc_os_none.a`, `libsc_math_core.a`, `libsc_math_exact.a`,
  `libsc_math_system.a`, and so on through their own `mk/rt_*.mk` fragments).

`mk/runtime.mk` owns the macro

```make
$(call sc_rt_archive,NAME,SRCS,FLAGS)
```

It builds `$(B)/rt/libsc_NAME.a` from the explicit source list `SRCS`, one C
file per object file, with objects in `$(B)/rt/obj/NAME/`.  Objects are named
by source basename, so equal basenames in different archives never collide.
`SRCS` is always an explicit per-archive list (a directory wildcard for the
archive's own directory, plus any explicitly named `common/` sources); there is
no implicit fold of a shared `common/` directory into every archive.  An empty
source list defines no archive; the fragment only adds an archive to
`ALL_TARGETS` when its source list is non-empty.

The same macro also defines sanitizer builds of the same sources and the
sanitizer archive `$(B)/rt-san/libsc_NAME.a`, with objects in
`$(B)/rt-san/obj/NAME/`.  Release archives under `$(B)/rt/` are built without
sanitizer flags because generated programs link them; only `tests/runtime/`
uses the `rt-san` builds.

Each public entry point lives in its own `.c` file so a static archive pulls in
only the objects a program references; the trap archive's shared, allocation-free
formatting helpers live together in `runtime/trap/trapfmt.c`.  The link step
assembles archives in the order thread, GC, OS, math, trap, platform, mem.

### Atomic templates

Sources whose basename matches `atomic_*.c` are templates over the width
macro `SC_W`.  `sc_rt_archive` compiles each such source once for
`SC_W` = 8, 16, 32 and 64 into separate objects
(`<stem>.8.o`, `<stem>.16.o`, `<stem>.32.o`, `<stem>.64.o`) and archives all
four in both the release and sanitizer variants.  Non-template sources are
compiled once.  `SC_W` is defined only for these template objects.

## 2. Compiler flags

`RTFLAGS` is the common runtime C99 flag set:

```
-std=c99 -Wall -Wextra -pedantic -Werror -O2 -g
```

Every runtime object also sees `-Iruntime/include`.  The third argument of
`sc_rt_archive` appends archive-specific flags:

- `mem`: `-fno-builtin` and, when the C compiler accepts it (probed by a
  syntax-only test, since GCC has it and Clang rejects it),
  `-fno-tree-loop-distribute-patterns`, so the optimiser cannot turn the
  freestanding `memcpy`, `memmove`, `memset` and `memcmp` implementations into
  calls to themselves;
- `os_posix`: `-D_DEFAULT_SOURCE -Iruntime/os/posix -Iruntime/thread/single`;
- `os_stdc`: `-Iruntime/os/stdc -Iruntime/thread/single`;
- `thread_single`: `-Iruntime/thread/single`.

Headers inside one runtime directory are found relative to the source file by
quoted include; the public headers are in `runtime/include` and each binding's
`safec_*_conf.h` is found through its `-I` directory.

Runtime unit tests use `RTFLAGS` plus
`-fsanitize=address,undefined -fno-sanitize-recover=all` and link the
matching `$(B)/rt-san/` archives.  `test-rt-core` runs
`tests/runtime/test_core_*.c`, `tests/runtime/test_single_hooks.c` and
`tests/runtime/hdrcheck.sh`; `test-rt-os` runs
`tests/runtime/test_posix_*.c` and `tests/runtime/test_stdc_*.c`.  Both
accept `ONLY=test_X` to select one test, and `test-rt-os` is only added to
`TEST_TARGETS` once an OS test exists.  `mk/runtime.mk` never defines
`test-rt` itself: the top-level Makefile dispatches every `test-rt-*` target
listed in `TEST_TARGETS`.

## 3. Platform hook contract

The hooks are declared in `runtime/include/safec_platform.h` and specified in
`spec/bindings.md` §6:

```c
void sc_platform_trap(const uint8_t *msg, size_t len);
void sc_platform_abort(void);
int  sc_platform_entropy(uint8_t *buf, size_t n);   /* optional */
```

- `sc_platform_trap` receives one complete trap line as bytes (`len` includes
  the trailing `\n`; the buffer is not NUL-terminated) and writes it to the
  diagnostics channel.  It may be called from any thread, must not allocate or
  call back into SafeC code, and must return normally.
- `sc_platform_abort` ends the program and never returns; the trap routines
  call it immediately after `sc_platform_trap`.  No drop or defer runs between
  the two, and the exit status is the platform's status for `abort`.
- `sc_platform_entropy` fills all `n` bytes or returns a negative `-SC_E_*`
  status.  It is optional: a binding with no platform generator of its own
  uses it only when the target file selects `entropy = hook`, and a missing
  definition is a link error (E406).

The same header declares the C `errno` shim `int sc_errno_get(void)` and
`void sc_errno_set(int)` (`spec/language.md` §13.4, `spec/lib/error.md`):
`errno` is a macro and cannot be named from SafeC, so `std/error` reaches it
through these two functions, implemented in `runtime/platform/` beside the
hook objects (one function per object).

The hosted defaults live in `runtime/platform/` — one object per function,
`fwrite` of the bytes to `stderr`, then `abort()` — and are linked whenever a
program contains a trap site.  On a freestanding target the program or board
support package defines the hooks; libsafec supplies no diagnostics channel
there and a missing hook is E406.  A user definition in an object linked before
the archives replaces the hosted default.

The trap formatting routines in `runtime/trap/` compose the line
(`FILE:LINE:COL: trap: KIND`, bounds as `index I out of range for length N`,
explicit messages escaped as `\xNN` and truncated after 1024 bytes with `...`)
into a bounded local buffer and then call `sc_platform_trap` and
`sc_platform_abort`; the dynamic text of the startup, stub and deadlock forms
is escaped and truncated the same way.  The archive also provides
`sc_trap_startup(binding, reason)` (`startup: BINDING binding init failed:
REASON`), `sc_trap_stub(family, fn)` for the `none` stubs
(`FN: trap: binding not selected: FAMILY`) and `sc_trap_deadlock(what)`
(`deadlock: WHAT would block forever (single thread binding)`) for the `single`
thread binding.

### Test capture

`tests/runtime/rt.h` supplies the C99 `CHECK` macros and a capture hook for
`sc_platform_trap`: by default it defines `sc_platform_trap` to copy the line
into `rt_trap_msg`, record `rt_trap_len`, set `rt_trap_caught` and jump back
through `longjmp(rt_trap_jmp, 1)`.  A test arms the capture with `RT_TRAP_RESET()`
and `if (setjmp(rt_trap_jmp) == 0) { ... }`; a trap returns through the `else`
path instead of aborting the test process.  Define `RT_NO_TRAP_CAPTURE` before
including `rt.h` in a test that links and exercises the hosted platform archive
directly (for example a child-process test of `sc_platform_trap` and
`sc_platform_abort`).

## 4. Headers and binding conf headers

Public headers are `runtime/include/safec_base.h`, `safec_platform.h`,
`safec_trap.h`, `safec_thread.h`, `safec_os.h`, `safec_gc.h` and
`safec_math.h`.

- Each public header compiles alone under `-std=c99 -pedantic -Werror` and
  includes only `<stddef.h>`, `<stdint.h>` and other `safec_*.h` headers.  It
  never includes a platform or C-library header (`<unistd.h>`, `<pthread.h>`,
  `<stdio.h>`, `<string.h>`, `<atomic.h>`, ...).  Generated C remains C99 and
  includes only the headers its output contract names.
- Every declared name starts with `sc_` or `SC_`.  The compiler-generated
  names (`sc_program_init`, `sc_layout_chk_N`) are not libsafec declarations.
- `safec_os.h` puts every prototype on one line so the `none` stub generator
  can read the header mechanically.  No separate per-binding OS header is
  added; `safec_os.h` is the one OS declaration header.
- Platform-specific sizes and availability belong in the binding's conf
  header, not in the public header:

  | Binding directory | Conf header | Included by |
  |---|---|---|
  | `runtime/thread/single/` | `safec_thread_conf.h` | `safec_thread.h` |
  | `runtime/os/posix/` | `safec_os_conf.h` | `safec_os.h` |
  | `runtime/os/stdc/` | `safec_os_conf.h` | `safec_os.h` |

  A conf header defines the storage sizes (`SC_*_SIZE`), capability macros
  (`SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64`, the
  `SC_HAS_*` OS capabilities) and the platform ABI constants of its binding.
  It is found by the `-I` directory the archive's `sc_rt_archive` call passes;
  a binding archive must pass `-Iruntime/<area>/<binding>`.
- Binding sources may include their own conf header and internal headers;
  generated code never sees them.  All-zero bytes are valid initial storage
  for every concurrency object (`SC_*_INIT` and `SC_ATOMICn_INIT(v)` follow
  `spec/bindings.md` §2.2).
- `tests/runtime/hdrcheck.sh` is the one header check for runtime headers.  It
  compiles each `runtime/include/*.h` and each binding conf header alone under
  `-std=c99 -pedantic -Werror`, rejects platform includes and checks that every
  declared name starts with `sc_` or `SC_`.  New bindings add no second script.

## 5. Adding a binding

1. **Pick the archive name.** Families without a binding use
   `libsc_<family>.a`; bound families use `libsc_<family>_<binding>.a`.  The
   binding's state stays in its own directory `runtime/<area>/<binding>/`.
2. **Write the conf header.** Add `safec_<area>_conf.h` in that directory with
   the sizes, capability macros and ABI constants of the binding; include it
   from the public `runtime/include/safec_<area>.h`.  Do not put platform
   headers in either header.
3. **Write the sources.** One public entry point per `.c` file, one object per
   file.  Put shared non-binding helpers in explicitly named source files, not
   in an implicit `common/` fold.  Any width-templated atomic source must be named
   `atomic_*.c` and use `SC_W`.  Define the binding's ABI marker object
   (`sc_<area>_abi_1`) in its own source; an OS binding also references
   `sc_thread_abi_1` so a mismatched pairing fails at link (E406).
4. **Add a fragment.** Create `mk/rt_<binding>.mk` (or `mk/rt_<family>.mk`)
   and call `sc_rt_archive` with the explicit source list and flags, for
   example:

   ```make
   RT_FOO_SRC := $(wildcard runtime/foo/bar/*.c) runtime/foo/common/util.c
   ifneq ($(strip $(RT_FOO_SRC)),)
   $(call sc_rt_archive,foo_bar,$(RT_FOO_SRC),-Iruntime/foo/bar)
   ALL_TARGETS += $(B)/rt/libsc_foo_bar.a
   endif
   ```

   Do not edit `compiler/Makefile` and do not redefine `test-rt`.  If the
   binding has extra platform defines (like `-D_GNU_SOURCE` for `os_posix`),
   append them to the third argument.
5. **Add tests.** Put tests in `tests/runtime/` named
   `test_<archive-prefix>_*.c`; the test target compiles them with the
   sanitizer flags into `$(B)/rt-san/` and links the sanitizer archives.  Add
   the target to `TEST_TARGETS` from the fragment and support `ONLY=test_X`.
   Reuse `tests/runtime/rt.h` for checks and trap capture; do not add a second
   header check script.
6. **Record the capability surface.** Update the driver's binding capability
   table and the target-file defaults when the binding adds capabilities, so
   `std/target` constants report selection without reading the binding source.
