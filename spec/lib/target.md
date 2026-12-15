# std/target: compile-time target constants for `when`

Date: 2026-12-05
Status: Candidate (proposal until the user approves it)
Tier: compile-time (`spec/stdlib.md` §5; constants fixed before Step 3, zero run-time cost)
Anchor: none. Constrained by `language.md` §3.4 (`when`, Q110), §3.2 (compile-time values), §0.3 and §14.3 (target assumptions, implementation-defined behaviour), §3.3 and Q67 (one configuration for `cinclude` and the C compiler), §11.4 (GC binding), `spec/concurrency.md` §1, §7 and `spec/modules-and-tooling.md` §5 (thread binding, `--thread-binding`)
Depends on: none
Replaces: `#if defined(__linux__)`, `__x86_64__`, `__BYTE_ORDER__`, `UINTPTR_MAX`/`SIZE_MAX` probes, `-DHAS_GC`-style feature flags

## 1. Purpose and scope

`std/target` names the properties of the build's target that source code may branch on: architecture, operating system, byte order, pointer width, and whether a garbage collector and real threads are available. They are ordinary compile-time constants, used in `when (...)` conditions (`language.md` §3.4) so that a unit selects declarations, imports or `cinclude`s for the target without a preprocessor (REQ-1).

The constants are compile-time values of plain enum, `u32` and `bool` types, so they are legal in the interpreter, in `when` conditions, in array lengths, in patterns, in `const` initialisers and in propositions (`language.md` §3.2). They carry no floats. The module does not describe layout (`std/meta` does), does not read the environment of the program (`std/os`), and does not probe the machine the compiler runs on: the target is the machine the generated C is built for.

Existing facilities: none. `language.md` has `when` and `error` only; a source file cannot today ask for the architecture or the OS (conflicts checked in §10).

## 2. Import

```
use target = include(std/target.sc);
```

Qualified use is recommended (`target.OS`, `target.Os.Linux`): the unqualified names `OS` and `ARCH` clash easily (E203). After the import the types of §3 and the constants of §3 are in scope. Because a `when` branch that is not taken is neither parsed nor name-resolved (`language.md` §3.4), a branch may import or name items that exist on another target only:

```
when (target.OS == target.Os.Linux) { use sys = cinclude(sys/epoll.h); } else { ... }
```

## 3. Types

```
pub enum Arch   { X86, X86_64, Arm32, Aarch64, Riscv32, Riscv64, Wasm32, Other }
pub enum Os     { Freestanding, Linux, Macos, Windows, Freebsd, Netbsd, Openbsd, Other }
pub enum Endian { Little, Big }

pub const ARCH:        Arch;
pub const OS:          Os;
pub const ENDIAN:      Endian;
pub const PTR_BITS:    u32;
pub const USIZE_BITS:  u32;        // (new)
pub const HAS_GC:      bool;
pub const HAS_THREADS: bool;
pub const HAS_CLOCK:   bool;       // (new, Q142) `sleep`, `scope timeout(...)`, timed `select` arms: `SC_HAS_CLOCK` of the thread binding
pub const HAS_LOCK_FREE_ATOMIC64: bool;  // (new, Q170) information only: `SC_HAS_LOCK_FREE_ATOMIC64` of the thread binding, true when the 64-bit atomics are lock-free
pub const HOSTED:      bool;       // (new)
pub const DEBUG:       bool;       // (new, consistency pass) debug build: `debug_assert*` of std/assert are enabled
pub const HAS_C_SETJMP: bool;      // (new, Q172) target C-library capabilities, from the target file (`spec/bindings.md` §1.4)
pub const HAS_C_STDIO:  bool;
pub const HAS_C_STDLIB: bool;
pub const HAS_C_TIME:   bool;
pub const HAS_C_MEM:    bool;      // the toolchain provides memcpy, memmove, memset, memcmp (otherwise libsafec's freestanding ones are used)

// OS-binding capabilities (new, consistency pass; requested by std/os, used by std/fs, std/process, std/net, std/time).
// Each is the value of the macro `SC_HAS_<NAME>` of the selected OS binding (`std/os` §9.2); all are false when HOSTED is false.
pub const HAS_ARGS:          bool;    // os.args
pub const HAS_ENV_READ:      bool;    // os.env_get (the snapshot of sc_os_init; C99 getenv in the stdc profile)
pub const HAS_ENV:           bool;    // os.env_vars, c_setenv, c_unsetenv (Q174)
pub const HAS_CWD:           bool;    // os.cwd, set_cwd, exe_path, temp_dir, home_dir, pid, hostname, parallelism (host-query group)
pub const HAS_SIGNALS:       bool;    // os.Signals (polling at least)
pub const HAS_SIGNALS_POSIX: bool;    // signals beyond Interrupt and Terminate
pub const HAS_ENTROPY:       bool;    // os.OsEntropy
pub const HAS_FS_STDC:       bool;    // std/fs subset over C99 FILE *
pub const HAS_FS:            bool;    // full std/fs
pub const HAS_SYMLINK:       bool;    // fs.symlink, read_link
pub const HAS_PROCESS:       bool;    // std/process
pub const HAS_SHELL:         bool;    // process.shell (C99 system)
pub const HAS_CLOCK_MONO:    bool;    // time.Instant
pub const HAS_CLOCK_WALL:    bool;    // time.SystemTime.now
pub const HAS_LOCAL_TZ:      bool;    // SystemTime.local_offset_min
pub const HAS_NET:           bool;    // std/net sockets
```

The constants are *intrinsic constants* (`pub const NAME: T;`, no initializer; `language.md` §3.1, Q147): the unit is compiler-provided, like the prelude, and the compiler supplies each value from the target configuration (§5). This declaration form is legal only in a compiler-provided unit (E116 elsewhere). The interface exports the declarations and no bodies (the same convention as `std/meta`).

- `Arch`, `Os`, `Endian` are plain enums (`language.md` §4.3b): `Copy`, `Zeroable` (the first variant), `Send`, `Sync`, not owners, not GC-carrying. They have the compiler-provided `PartialEq` and `Eq` (Q136), so `==` and `!=` work on them in compile-time code; they have no ordering. `as` converts to the variant number, which is not stable across versions of the standard library and must not be relied on.
- `Other` stands for a target the library does not name. It never means "unknown": the build knows the target, only the name is missing. Adding a variant is a compatible change only for code that has a `default` arm or compares with `==`; an exhaustive `match` on `Arch` or `Os` is not recommended.
- `Os.Freestanding` is a target with no operating system interface (bare metal, a kernel): `HOSTED` is `false`. `Os.Linux` with `HOSTED == false` is legal (a Linux kernel module).
- `PTR_BITS`: the width in bits of a data pointer (`ptr(T)`, `ref`, `own`) on the target, a multiple of 8, as lowered to C (`void *`). `USIZE_BITS` is the width of `usize` and `isize` (`size_t`, `language.md` Q69). They are equal on every target SafeC supports in practice; they are separate because C99 does not guarantee it.
- `ENDIAN`: the byte order of multi-byte integer objects. Mixed-endian targets are not supported and are refused at the build, as targets with a `FLT_EVAL_METHOD` other than 0 are (`language.md` §4.1).
- `HAS_GC`: a garbage-collector binding is *selected* for this build (`language.md` §11.4, Q158): it reports availability, never use, so a unit that tests it does not by that make the GC linked.
- `HAS_THREADS`: the selected thread binding runs tasks on more than one thread, that is, it defines `SC_THREAD_PARALLEL` as 1 (`spec/concurrency.md` §1, §7.1); it is `false` for the single-threaded stub binding `single`, and for a build with no usable binding.
- `HAS_CLOCK`: the selected thread binding defines `SC_HAS_CLOCK` as 1 (`spec/concurrency.md` §7.1). Without it, `sleep`, `scope timeout(...)` and a timed `select` arm are E200 at the use site naming the capability (Q142).
- `HAS_LOCK_FREE_ATOMIC64` (Q170): the selected thread binding defines `SC_HAS_LOCK_FREE_ATOMIC64` as 1, meaning its 64-bit `sc_atomic64_*` operations are lock-free. It is **information only, not a gate**: `std/atomic` is always available (a binding without native atomics implements them with a lock) and `Atomic(u64)` always exists, so no item is declared `when` it and no diagnostic names it. A program that wants to avoid a lock-protected 64-bit counter tests it with `when`; `Atomic.is_lock_free()` (`atomic.md` §6) is the per-type run-time form. `Arc` counts are `Atomic(usize)`.
- `HOSTED`: the target provides a hosted C99 implementation (`language.md` §0.3: hosted or freestanding). The binding-backed items of `std/io`, `std/fs`, `std/os` and the other OS-binding modules are usable only when the OS binding is selected, which a hosted preset does by default (Q171; there is no Tier 3).
- `DEBUG`: `true` for a debug build, `false` for a release build. It is the switch of `std/assert` (`debug_assert*` evaluate their condition only when `DEBUG` is `true`; `std/assert` re-exports it as `DEBUG_ASSERTIONS`, `assert.md` §Types). Set by the build: `--release` makes it `false`, the default is `true`; the report states `debug assertions disabled` for a release build, since the release build changes which checks run (compare `--f-disable-boundscheck`, `language.md` §15.3). It is a build constant like the others, so it is part of the target configuration (L-target-6) and the same in every unit. It does not change the semantics of traps, `requires` or bounds checks. (L-assert-3, resolved in consistency pass.)
- `HAS_*` capabilities (**(new)**, requested by `std/os` L-os-2, resolved in consistency pass): one `bool` per capability macro `SC_HAS_<NAME>` of the OS binding header (`std/os` §9.2). The naming rule is `HAS_` plus the macro name without `SC_HAS_`. They are derived from the selected OS binding (`--os-binding=posix|windows|stdc|PATH`) exactly as `HAS_THREADS` is derived from `--thread-binding`; `HOSTED == false` forces every one to `false`. A hosted module declares an item only `when (target.HAS_X)` (`std/os` §9.3); a program tests the same constants to select an alternative implementation. `HAS_ENTROPY` was missing from `std/os`'s own list and is added with `os.OsEntropy` (`os.md`). **Target C-library capabilities (Q172):** each capability of the target file (`c_setjmp`, `c_stdio`, `c_stdlib`, `c_time`, `c_mem`, `spec/bindings.md` §1.4) is also a constant, `HAS_C_SETJMP`, `HAS_C_STDIO`, `HAS_C_STDLIB`, `HAS_C_TIME`, `HAS_C_MEM`, so `HAS_*` reports both binding families and target capabilities; like the others it reports selection, never use. The `stdc` binding sets `HAS_ARGS`, `HAS_ENV_READ`, `HAS_FS_STDC`, `HAS_SHELL`, `HAS_SIGNALS` (polling), `HAS_CLOCK_WALL` (whole seconds) and nothing else.

## 4. Requirements

None declared, none satisfied.

## 5. Functions and methods

There are no functions. Each constant has these rules.

- **When fixed.** The values are the *target configuration* of the build. They are fixed before the first unit is lexed and are the same in every unit of the program, in every `when`, `comptime fn` and proof. A unit compiled under a different configuration is stale and is rebuilt (L-target-6, Q158).
- **Source of the values (Q158).** The build gives one target configuration to the SafeC compiler and to the C compiler (`language.md` Q67), defined in `modules-and-tooling.md` §5:
  - `--target=NAME` selects a **preset**, a target-description file (`key = value` lines over a fixed key set, unknown keys an error) found in the toolchain's target directory; `--target=./board.target` (a value containing `/`) is a user file. The default is the host preset. A preset gives `ARCH`, `OS`, `ENDIAN`, `HOSTED`, `PTR_BITS`, `USIZE_BITS`, `DEBUG`, the layout-model sizes and alignments (Q146) and the three binding names;
  - the options `--endian=little|big`, `--ptr-bits=N`, `--usize-bits=N`, `--freestanding` (`HOSTED` false), `--release` (`DEBUG` false, a recorded configuration field) and the binding options override fields of the preset;
  - `--os-binding=posix|windows|stdc|none|PATH` selects the OS binding whose `SC_HAS_*` macros give the `HAS_*` capability constants (default: the preset's, `none` for a freestanding one);
  - `HAS_GC` is `true` iff a GC binding is selected: `--gc-binding=boehm|PATH|none` (default `none`, so `false`); `HAS_THREADS` is `true` iff the selected thread binding (`--thread-binding`, default from the preset, `single` as the fallback) defines `SC_THREAD_PARALLEL` (the macro, not the binding name; a custom `PATH` binding says so itself). The capability macros of every binding header are one table in `modules-and-tooling.md` §5.
- **Checking.** C99 can check the pointer and size widths at compile time, so every C-checkable claim of the configuration (pointer width, `size_t`, the sizes and alignments of the primitive types) gets an `sc_layout_chk` typedef in the generated C of every unit that mentions it, for example `typedef char sc_H...[(sizeof(void *) * CHAR_BIT == PTR_BITS) ? 1 : -1];` and the same for `size_t` and `USIZE_BITS` (negative array size on mismatch, E405; `CHAR_BIT` is `8` on every supported target, as `uint8_t` requires). `ARCH`, `OS`, `ENDIAN`, `HOSTED` cannot be checked from C99 constant expressions and are trusted (§7). The configuration also records the C compiler's identity and a hash of its predefined-macro set; the build report records both sides for `cinclude` (L-target-4). A mismatch of recorded configurations rebuilds the unit; a link of units that cannot be rebuilt is E406.
- **Layout model (Q146).** The target configuration also fixes the layout model that the compiler uses for `sizeof(T)`, `alignof(T)` and `meta.offset_of` in compile-time positions (an array length, a `when` condition, `eval`, a top-level `const`, a proof term; `language.md` §7.1): the size and alignment of each primitive and pointer type of the target, and the C struct-layout rule (fields in declaration order, each aligned to its own alignment, the size rounded up to the struct's alignment; `[0]T` and a struct with no fields have size 1, `void` size 0). Run-time uses of `sizeof` and `alignof` need no model: they lower to the C `sizeof` and `SC_ALIGNOF`. For every compile-time-evaluated value the generated C carries a check (`typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1 : -1];`) and a disagreement between the model and the C compiler is E408, naming the type, the target and both values. `std/target` is a compiler-provided unit (`modules-and-tooling.md` §5, Q147).
- **Use.** A constant is `pub const` of its type and may appear anywhere a constant expression is allowed (`language.md` §6.4). A `when` condition built from them is a compile-time `bool` (E602 otherwise, `language.md` §3.4). Comparing an `Os` with an `Arch` is a type mismatch (E300), and naming a variant that does not exist is E200.
- **Proofs.** The constants are closed terms, so a proof or law may mention them and `when` is accepted in a proof def with a closed condition (`rules.md` §C.2). A proof that depends on them holds for the configuration it was checked under; the core file and the report record the full configuration, extending the target widths of `rules.md` §C.3 (L-target-6).
- **Dynamic files.** `HAS_GC` must be `true` for a program that contains a dynamic file or uses `Dyn` or `gc(T)`; otherwise the first use of `gc(T)`, `gc.*`, `Dyn` or the dynamic file is E214 with a fix-it naming `--gc-binding` (`language.md` §11.4, Q158, `spec/dyn.md` §5).

## 6. Errors

`std/target` declares no error type. Diagnostics from `language.md` §15.2:

| Code | Raised when |
|---|---|
| E602 | a `when` condition built from the constants is not a compile-time `bool` |
| E300 | an `Arch`, `Os` or `Endian` compared with a value of another type |
| E200 | an unknown variant or constant name (a name from a later version of the library, or a typo) |
| E203 | an unqualified import clashes with `OS` or `ARCH` |
| E404 | an interface compiled under a different target configuration is stale and the implementation reports instead of rebuilding |
| E405 | the C compiler rejected a pointer-width check of §5: the configuration does not match the C compiler |
| E406 | units that cannot be rebuilt (prebuilt interface and object without source, a hand-assembled link) were compiled under different configurations, or a binding was built for another ABI |
| E214 | a feature needs a binding or target capability that is not selected (`gc(T)`, `gc.*`, `Dyn` or a dynamic file with `--gc-binding=none`; a use of a binding-backed item of a library module whose binding or capability is not selected, for example `fs.read_dir` with `--os-binding=none` or `setjmp` without `c_setjmp`; reported at the use, Q171, Q172) |

## 7. Safety

No `unsafe`, no `unsafe satisfy`. A wrong `ARCH`, `OS`, `ENDIAN` or `HOSTED` in the configuration selects the wrong branch of a `when`; safe code cannot become unsound because of it (safe SafeC does not depend on byte order or pointer width), but `unsafe` code that reinterprets bytes or assumes a width (`union` reads, `ptr` casts, `asm`) can, as in C. For that reason `PTR_BITS` and `USIZE_BITS` are checked by the C99 test of §5, and `ENDIAN` is a trusted input. `HAS_GC` and `HAS_THREADS` cannot cause unsoundness: a use of a missing binding is a compile error (E214) or a link failure (E406); a `single` binding is the documented behaviour of `scope` (children run at start, a wait that nothing can satisfy traps, `spec/concurrency.md` §7).

## 8. C lowering and platform

No run-time code and no C definitions: the constants are folded into the generated C. A `when` keeps one branch; the other is never lowered, so a branch can name C headers, `asm` or foreign functions that exist on another target only (`language.md` §3.4). A constant used at run time lowers to its value (`language.md` §6.4). The only C emitted for this module is the pointer-width check typedefs of §5 and the build report line listing the configuration (`ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `HAS_GC`, `HAS_THREADS`, `HAS_CLOCK`, `HOSTED`, `DEBUG`, the `HAS_*` capabilities, and the GC, thread and OS bindings).

Freestanding targets: all constants are available and the module needs no OS; with `HOSTED == false`, `HAS_THREADS` is `false` unless the user supplies a thread binding for the target.

## 9. Examples

Select a hosted module and a foreign header by OS:

```
use target = include(std/target.sc);

when (target.HOSTED) { use io = include(std/io.sc); }

when (target.OS == target.Os.Linux) {
    use sys = cinclude(sys/epoll.h);
} else when (target.OS == target.Os.Macos) {
    use sys = cinclude(sys/event.h);
} else {
    error("no event loop for this target");
}
```

Inline assembly only where the target compiler has it (`asm` is a target extension, `language.md` §1.4, Q63); the other branch is not parsed:

```
fn cpu_relax() {
    when (target.ARCH == target.Arch.X86_64) { unsafe { asm("pause"); } }
    else when (target.ARCH == target.Arch.Aarch64) { unsafe { asm("yield"); } }
    else { }
}
```

Width-dependent constant and a compile-time check with `std/meta`:

```
const HASH_SEED: u64 = when (target.PTR_BITS == 64) { 0x9E3779B97F4A7C15 } else { 0x9E3779B9 };
meta.static_assert(target.USIZE_BITS == sizeof(usize) * 8, "usize width mismatch");
```

Use real threads when there are some:

```
fn work(xs: []u64) -> u64 {
    when (target.HAS_THREADS) { return parallel_sum(xs); } else { return serial_sum(xs); }
}
```

## 10. Open questions

**Conflicts checked** (by searching `language.md`, `grammar.md`, `concurrency.md`, `modules-and-tooling.md`, `memory.md`; none is resolved here):
- **No existing target facility.** `language.md` has `when` and `error` (§3.1, §3.4) and no names for target properties, so there is nothing for these constants to conflict with. The only means today are `-D`/`-U` flags that `cinclude` passes to the C preprocessor (`language.md` §3.3, Q67), which reach C headers but not SafeC code.
- **`--thread-binding`.** The thread binding is chosen with `--thread-binding=c11|posix|single|PATH` and, by default, comes from the target preset with `single` as the fallback (`modules-and-tooling.md` §5). `HAS_THREADS` is defined from the binding's `SC_THREAD_PARALLEL` (§5), so it is known once the binding is resolved. (Settled by Q158.)
- **GC binding.** Settled by Q158: `--gc-binding` selects it (default `none`) and "linked" means selected and used; see L-target-2.
- **Interfaces and staleness.** Settled by Q158: staleness includes the configuration hash. See L-target-6.

**Questions.**
- **L-target-1: how the configuration is obtained.** **Resolved (Q158):** presets are target-description files (`--target=NAME` in the toolchain target directory, `--target=./board.target` for a user file; `key = value`, fixed key set), the default is the host preset, the options override fields, and every C-checkable claim gets an `sc_layout_chk` typedef (§5).
- **L-target-2: `HAS_GC` and the GC binding.** **Resolved (Q158):** `--gc-binding=NAME|none`, default `none`; `HAS_GC` reports selection, not use; using `gc(T)`, `gc.*`, `Dyn` or a dynamic file with none selected is E214 at the first use; "linked" means selected and used (`modules-and-tooling.md` §5).
- **L-target-3: meaning of `HAS_THREADS`.** **Resolved (Q158):** it comes from the binding's capability macro `SC_THREAD_PARALLEL`, not from its name (`concurrency.md` §7.1); `HAS_CLOCK` likewise from `SC_HAS_CLOCK` (Q142); the macros are one table in `modules-and-tooling.md` §5.
- **L-target-4: relation to `cinclude` macros.** **Resolved (Q158):** the build report records both sides, the identity of the C compiler and a hash of its predefined-macro set enter the configuration and staleness, and there is no stricter agreement check in v1.
- **L-target-5: additional constants.** **Resolved (group C):** keep sixteen `HAS_*` booleans; add constants only on demand. `HOSTED`, `USIZE_BITS`, `DEBUG` and the sixteen `HAS_*` capability constants (`HAS_ARGS` ... `HAS_NET`, §3) are **(new)**; `DEBUG` closes L-assert-3 and the `HAS_*` set closes L-os-2 (consistency pass). Open: whether the capability set should be one `Caps` struct or a bit set instead of sixteen constants (recommended: keep sixteen `bool`s, so each is usable directly in a `when` condition and a new capability is a compatible addition). Not included: `CHAR_BIT` (always 8), the integer widths of the `c_*` types (`language.md` §13.2, they are `sizeof(c_long) * 8`), floating-point properties (floats are outside compile-time code, Q46), `HAS_ATOMICS`. Recommendation: add only on demand; keep `HOSTED` because `OS == Freestanding` does not cover a Linux kernel module.
- **L-target-6: staleness and the core file.** **Resolved (Q158):** every interface records the full configuration (with the C compiler identity and predefined-macro hash) and staleness compares the configuration hash; a mismatch rebuilds, and E406 is only for units that cannot be rebuilt or a hand-assembled link that mixes configurations (`modules-and-tooling.md` §5); the core file takes its target widths from the same record (`rules.md` §C.3).
- **L-target-7: naming.** `Os.Freestanding` rather than `None` (`None` is a prelude variant name, Q86); `Arch.Arm32` covers AArch32 only (the name says so; `Aarch64` is the 64-bit ARM); `Wasm32` has no OS (`Os.Freestanding` or a future `Wasi`). Recommendation: accept; extend the enums by adding variants, which `Other` makes unnecessary for programs that do not care. **Resolved (group C):** `Arch.Arm` is renamed `Arch.Arm32`, `Aarch64` is kept; the other naming choices are accepted.
