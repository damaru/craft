# PRD: Craft compiler M8, linking and bindings at scale (capability analysis, E214, link-time coherence and pairing, libsafec bindings, CORE-MATH, freestanding, shared/static libraries)

Status: draft (reviews R4/R5 applied, 2026-12-07; shared/static library emission added 2026-12-16)
Workspace: existing (`compiler/` on master)
Parent: docs/plans/safec-compiler.md (milestone M8; Requirements 22–25 in their M8 part)
Depends on: M0 (build layout contract, driver tables), M2 (`.sci` registry, `TargetCfg`, `iface_config_hash`, `unit_in_std_dir`), M3 (`traits.h` `ty_is_gc_carrying`, `ADF_GC_CARRYING`), M4 (`@sats` reader, `sat_overlap`, `coh_check_all`, `Inst.at`), M5 (`sir/intrin.h` `IN_*`, `SirUnit`), M6 (every driver and link mechanism, `sumry.h`, `unit_pipe.h`, `mk/runtime.mk`, the runtime headers, presets), M9.0 (ABI-1 `safec_thread.h`). Names follow the owner plans as reconciled after reviews R1–R5.
Related: `spec/bindings.md` (all), `spec/modules-and-tooling.md` §5, `spec/language.md` §0.3, §2.4, §4.1, §11.4, §14.4, §15.2 and Annex A rows Q144 Q148 Q158 Q171 Q172 Q176, `spec/rules.md` H.2–H.4, `spec/lib/target.md`, `spec/lib/math.md`, `spec/memory.md`, `spec/generics.md` §1 (Q71)

## Problem

M6 builds the driver and link mechanisms (C compiler probe with macro-set hash, FP flags and E409, presets including `arm32-none`, the linked set from `@fnsum` summaries, `sc_program_init`, the link-check table, linker-message mapping, freestanding links) and a minimal libsafec (`single` thread subset, `posix`/`stdc` OS bindings, trap, platform hooks, `mem*`). What M6 leaves to M8 (decision R4-2: M6 owns the mechanisms, M8 extends them):

- **E214 at the use** (Q171, Q172; `spec/bindings.md` §1.4): M6 records per-function leaf uses and call edges in `Summary`, but only with a prefix stub table and without positions; nothing closes the summaries transitively, nothing reports E214, and the GC language features (`gc(T)`, `gc.*`, `Dyn`, `pragma(dynamic)`) under `--gc-binding=none` are unchecked.
- **Link-time coherence** (rules.md H.3, program check 1) and the **thread × GC pairing** rule (`spec/bindings.md` §1.6) are empty rows of M6's link-check table.
- The bindings M6 does not ship: the **posix and c11 thread bindings** (§2.4) against M9.0's ABI-1 header, the **Boehm GC adapter** (§4) implementing M6's `safec_gc.h`, the **`none` stubs** for the OS families (§1.5), and the **math binding** (§5) with its exact operations. The user chose **CORE-MATH** (MIT, correctly rounded) as the math source (decision R4-1; FreeBSD msun was rejected).
- The binding table (archives, libraries, link pins, capability macros) and the binding-selection options for the bindings M8 adds.
- **Shared and static library builds for C/C++/Rust hosts**: `safec build` currently only targets executables rooted at `main`; there is no `--emit-lib=static|shared` mode, no exported-root reachability from `pub extern "C" fn`, no default hidden symbol visibility / `SC_EXPORT` macro to prevent internal symbol collisions across `.so` boundaries, and no `--emit-header=PATH` C/C++ header generator.

## Goal

At the end of M8:

1. `safec compile` reports **E214 at the use** for every row of the E214 suite, never at an import, with a fix-it naming the option or target-file key; `@fnsum` records carry the capability bits and call positions M8 adds.
2. `safec build` over a multi-unit program (generics instantiated in several units, a wrapper library through `-I`) re-checks coherence from the interfaces, rejects incompatible thread × GC pairs, and links exactly the bindings the program uses (selected ∩ used, M6's `link_set.c` with M8's capability map).
3. libsafec ships the `posix` and `c11` thread bindings, the Boehm GC adapter, the `none` stubs, the `core-math` math binding (CORE-MATH ports, correctly rounded, f64 and f32), the exact operations and the `system` forwarders, one function per object file, tested under ASan/UBSan (TSan for threads).
4. The freestanding suite builds hook-only examples with user-defined `sc_platform_trap`/`sc_platform_abort`, `libsc_mem.a` and no libc, and the generated C for `arm32-none` passes a syntax check.
5. `safec build --emit-lib=static|shared [--emit-header=PATH]` builds C-ABI static (`.a`) and shared (`.so`) libraries rooted at `pub extern "C" fn` (with full link checks, `linked = selected ∩ used`, lazy-init-compatible bindings, hidden internal visibility, and a C/C++-compatible generated header), verified by linking and calling from C and C++ hosts (and Rust-compatible `extern "C"` ABI).

## Non-goals

- **No driver or link mechanism of its own** (decision R4-2). The C compiler probe, FP flags and E409 (incl. `FLT_EVAL_METHOD`), presets, `sc_program_init`, the check table, `ldmsg.c` (E406 from linker text), `link_run.c` (archive order, freestanding link), the build report and the CLI spellings of R4-8 are M6's. M8 edits M6 files only in the dedicated tasks named below.
- **No OS binding implementation.** The full `posix` OS binding (fs, proc, net, time) and `stdc` are M6's (decision R4-10); M8 adds only the generated `none` stubs, reading M6's `safec_os.h`.
- No `single` thread binding (M9d), no concurrency lowering (M9; M8 maps the concurrency intrinsics to the thread capability), no `safec test` (M10), no program checks 3 and 5 (M7e fills M6's `lchk_proofdeps.c`/`lchk_gate.c`, decision R4-4).
- No `.sci` format or section of its own besides capability bits inside M6's `@fnsum` records (decision R4-3); the former `@defs` section is dropped because M6's `@cexports` already lists external C names and `lchk_cnames.c` checks them.
- No Windows or macOS bindings; MSVC rows stay table data in M6. No self-built libgc; `PATH` bindings are linked and read for capability macros but not pairing-checked (R14).

## Requirements

Each is yes/no checkable. Suites are directories under `compiler/tests/`.

### Capability analysis and E214 (parent Req 22; Q171, Q172; `spec/bindings.md` §1.4)

1. `src/caps/caps.h` defines `CapSet` as a bit set over M6's `Cap` enum (`CAPB(c) = 1u << c`), the family mask (`CAP_OS CAP_FS CAP_PROC CAP_NET CAP_TIME`), the target mask (`CAP_C_SETJMP CAP_C_STDIO CAP_C_STDLIB CAP_C_TIME`), and `caps_selected(const TargetCfg*)` (families iff the OS binding is not `none`, `CAP_GC` iff the GC binding is not `none`, `CAP_THREAD` always, `CAP_C_*` from the target fields, `CAP_MATH` always). It declares no second `Cap` enum. Unit test: parse, names, `caps_selected` for each preset.
2. **Leaf map.** `capmap_leaf(const char *cname)` (installed with M6's `summary_set_leaf_fn`) classifies foreign C names: binding prefixes (`sc_os_ sc_env_ sc_sig_ sc_stdio_` → os; `sc_fs_`, `sc_proc_`, `sc_net_`, `sc_time_`; `sc_gc_` → gc; the thread names of §2.4 → thread; `sc_math_` → math) and an exact libc table (`setjmp longjmp _setjmp` → `c_setjmp`; the `<stdio.h>` stream and output functions → `c_stdio`; `exit abort system` → `c_stdlib`; `clock time` → `c_time`). `capmap_intrinsic(IntrinId)` (installed with the new `summary_set_intrin_fn`) maps M5's intrinsic rows: `IN_GC_*` → gc, `IN_SETJMP`/`IN_LONGJMP` → `c_setjmp`, `IN_SCOPE_*`, `IN_TASK_*`, `IN_SLEEP`, `IN_CHECKPOINT` → thread. Unknown names give no capability. Unit test over both tables.
3. **Positions in summaries.** M6's `Summary` records a source position for every leaf use and call edge (task g03 adds `summary_use_at`/`summary_call_at` and read accessors to `sumry.h` and makes M6's `sumry_note.c` pass the SIR origin position). A function value (address taken, including vtable construction for `dyn_*` coercions) is a call edge.
4. **Closure.** `caps_close` computes, per emitted function, the closed set `own ∪ closed(callees)` with an iterative Tarjan SCC (recursion cycles share one set); callees in other units take their closed set from the imported `@fnsum` records read through M6's reader; unknown callees contribute nothing. Unit test: chain, diamond, self and mutual recursion, imported summary, unknown callee.
5. **E214 at the use (family).** With `--os-binding=none`, a call or function value in a program unit whose callee's closed set meets the family mask is E214 at that expression, naming the item (demangled), the capability and the option (`--os-binding=posix`). A unit that only imports the module compiles (Q171). The pass runs as M6's `unit_pipe_hook(UP_AFTER_LOWER, …)` over the in-memory `Summary`, before anything is written.
6. **E214 at the use (target capability).** A closed set containing `c_setjmp`, `c_stdio`, `c_stdlib` or `c_time` whose target field is false is E214 at the use naming the target-file key; `c_mem` false never produces E214.
7. **E214 for GC features.** With `--gc-binding=none` (default), the first use per unit of `gc(T)`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`, a type with `ADF_GC_CARRYING` (`Dyn`, `DynList`, `DynMap`, M3), or a unit with `pragma(dynamic)` (`HirUnit.dynamic`) is E214 with the fix-it `--gc-binding=boehm` (`spec/language.md` §11.4). This is the only E214 implementation for GC features; M10 delegates to it (review R5).
8. **Generic instances.** E214 inside an instance is reported at the instantiating call (`Inst.at`, M4) when the capability arrives through requirement dispatch, otherwise at the use in the generic body.
9. When the OS binding is `none` and an item is also gated by a missing target capability, the family E214 wins (`spec/bindings.md` §3.6); `HAS_*` stay selection-based; untaken `when (target.HAS_GC)` branches are not checked.
10. **No cascades.** After E214 is reported at a use, the enclosing function's recorded closed set omits that capability, so its callers are not reported again.
11. **Library units** (decision R4-5). Units in the toolchain `std` directory (`unit_in_std_dir`) and compiler-provided units (`unit_is_compiler_provided`) are exempt: their summaries are computed and recorded, no E214 is raised inside them. Every other unit, wrapper libraries found through `-I` included, is a program unit.

### Link-time checks (parent Req 23; `spec/modules-and-tooling.md` §5 "Program checks", `spec/bindings.md` §1.6)

12. **Coherence at link** (program check 1, rules.md H.2/H.3). M8 fills M6's `src/driver/lchk_coh.c`: it reads `@sats` of every unit of the closure through M4's reader and runs M4's `coh_check_all`/`sat_overlap` across units; an overlap is E506 naming both satisfactions and both units. It works from interface text alone (a hand-edited pair of valid interfaces with overlapping satisfactions gives E506) and never accepts what a per-unit check rejected.
13. **Linked set uses the real leaf map.** M6's `link_set.c` computes selected ∩ used from `@fnsum`; with M8's `capmap_leaf` installed, a program that selects `posix` threads and `boehm` but uses neither links no `sc_mutex_*`, `GC_*` or `sc_os_*` member (`nm` test), and a program that uses `sc_os_cwd` links the OS and thread archives (Q144).
14. **Pairing check.** A new row `pairs` in M6's `link_checks[]` (`src/driver/lchk_pairs.c`) rejects a GC binding and a thread binding that cannot cooperate with E406 naming both. Table: `single×boehm`, `posix×boehm`, `c11×boehm` accepted. `PATH` bindings are not checked (stated in the report). When `posix` or `c11` and `boehm` are both linked, the link line pins `sc_gc_thread_register`/`sc_gc_thread_unregister` (`-Wl,-u,…`) so the thread binding's weak references resolve.
15. **Unselected families link the `none` stubs.** For every OS family whose binding is not selected, `libsc_os_none.a` is on the link line (it pulls only referenced members); a library object that names a family function therefore links, and the stub traps at run time.

### Binding table and options (Q158, Q172; `spec/lib/target.md` §3)

16. **Binding table.** `src/driver/bindtab.c` lists every binding M8 adds with its archives (in the order M6's `link_run.c` expects), extra libraries and link pins: thread `posix` (`libsc_thread_posix.a`, `-lpthread`), `c11` (`libsc_thread_c11.a`, `-lpthread`), GC `boehm` (`libsc_gc_boehm.a`, `-lgc`), math `core-math` (`libsc_math_core.a libsc_math_exact.a`), math `system` (`libsc_math_system.a libsc_math_exact.a`, `-lm`), the `none` OS stubs (`libsc_os_none.a`). M6's `link_run.c` reads it through one dedicated edit (task h11).
17. **Options.** M8's single driver task adds `--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding` and `--check-target` to M0c's option table (M6 owns every other build option, decision R4-8) and the `caps` Stage row that installs M8's hooks at session init.
18. **Math binding names.** The math key takes `core-math` or `system` (was `fdlibm`); the default of every preset is `core-math` (Q187). Task f05 verifies M2's `src/sema/tcfg.c` and M6's `targets/*.target` match `core-math|system` (editing only if any stale `fdlibm` value remains).
19. **`HAS_*` constants.** M6's `target_caps.c` gains the capability rows of the bindings M8 adds (`SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64` from the binding's `safec_thread_conf.h`; `HAS_GC` for `boehm`); a unit test checks every `HAS_*` constant for each preset × binding combination against `spec/lib/target.md` §3.

### libsafec bindings (parent Req 25; `spec/bindings.md` §1–§6)

20. **Layout and naming** (decision R4-11). Every function is one `.c` file and one object. Archives are built with M6's `$(call sc_rt_archive,NAME,SRCS,FLAGS)` from explicit source lists into `$(B)/rt/libsc_<family>_<binding>.a`: `libsc_thread_posix.a`, `libsc_thread_c11.a`, `libsc_gc_boehm.a`, `libsc_os_none.a`, `libsc_math_core.a`, `libsc_math_exact.a`, `libsc_math_system.a`; TSan variants `libsc_thread_{posix,c11}_tsan.a`. Runtime tests live in `tests/runtime/`; headers are checked by M6's single `tests/runtime/hdrcheck.sh` (M8 adds no second check). A test links a program using one function of each binding and checks with `nm` that only that member and its dependencies are present.
21. **posix thread binding** (`runtime/thread/posix` over `runtime/thread/common`): the complete surface of §2.4 as declared by M9.0's ABI-1 `safec_thread.h`, `sc_thread_abi_1`, capability macros (`SC_THREAD_PARALLEL 1`, `SC_HAS_CLOCK 1`), all-zero storage valid for every storage type (§2.2), `SC_*_INIT`, `SC_*_SIZE` ≥ implementation size (compile-time check), status codes (§2.3), writer-preference non-reentrant rwlock with `try_read` giving `SC_BUSY` while a writer waits (Q182), condvar bound to its first mutex (misuse traps), both waits cancellation points, `_nc` twins, one-shot cancellation hooks and `sc_task_off_cancel` waiting for a running hook (Q144), per-task slot and destructor, scope body as a task, thread registration with the GC binding when linked. Deadlines follow decision R5-10 (lazy: a deadline is observed at the next wait or checkpoint; hooks do not fire at expiry). Tests pass under TSan and ASan/UBSan.
22. **c11 thread binding** (`runtime/thread/c11`): same surface and tests via `<threads.h>`; it shares all code with `posix` except the primitive layer (`prim_*`). The files of `runtime/thread/common/` that M8 owns are `tcb.h impl.h prim.h` and the sources listed in M8b; M9's `common/{ring,util}.c`, `sc_ring.h`, `sc_util.h` belong to the `single` archive (M9d) and are not in M8's archives.
23. **GC adapter** (`runtime/gc/boehm`): implements the eight names of M6's `safec_gc.h` (`sc_gc_init`, `sc_gc_alloc`, `sc_gc_try_alloc`, `sc_gc_alloc_traced`, `sc_gc_try_alloc_traced`, `sc_gc_free_traced`, `sc_gc_thread_register`, `sc_gc_thread_unregister`), no finalisers, links the system libgc, initialises lazily, works from threads registered by the thread binding; allocation failure traps through M6's trap path. Tests skip with an explicit message when libgc is absent.
24. **`none` stubs**: generated from M6's `safec_os.h` (one prototype per line) by `runtime/tools/genstub.c`, one object per function, each calling M6's `sc_trap_stub(family, fn)` (line `FN: trap: binding not selected: FAMILY`). A coverage script fails when a declared function has no stub.
25. **Math binding `core-math`** (decision R4-1): `sc_math_NAME` and `sc_math_NAMEf` for `sin cos tan asin acos atan atan2 sinh cosh tanh asinh acosh atanh exp exp2 expm1 log log2 log10 log1p pow cbrt hypot`, ported from CORE-MATH (pinned commit recorded in `runtime/math/SOURCE.md`, MIT licence kept), **correctly rounded** in round-to-nearest. Port rules: rounding-mode and `fenv`/`errno` code removed (Craft assumes round-to-nearest, §4.1), `fma`/`fmaf` calls go to `sc_math_fma`/`sc_math_fmaf` (exact, R26), `__int128` arithmetic goes through `core_priv.h` helpers so the code compiles for 32-bit targets, no `<math.h>`. The only undefined symbols of `libsc_math_core.a` are members of `libsc_math_exact.a`. Results are bit-identical at `-O0/-O2/-O3`, with GCC and Clang, and equal to a checked-in golden file; where MPFR is available every corpus value equals the correctly rounded result; special values follow `spec/lib/math.md`. A correctly rounded `f32` result is the single IEEE `f32` result, so the "f32 computes in f32" sentence is met whatever the internal precision (Open question 12, decided).
26. **Exact operations** (`runtime/math/exact`): `sc_math_` + `sqrt fabs copysign floor ceil trunc round round_even fmod fmin fmax fma ldexp frexp modf` and their `f` twins, plain C99, no libm, no fenv, bit-exact against an integer reference (§5.2: the same under both bindings).
27. **`system` math binding** (`runtime/math/system`): generated one-function forwarders `sc_math_NAME` → `NAME` (compiled with `-fno-builtin`); a test checks they agree bit for bit with libm.
28. **Freestanding.** With `hosted = false` (M6's freestanding link), generated C plus the linked libsafec members of the freestanding examples reference no libc symbol (`nm -u` check), a build without `sc_platform_trap` fails with E406 naming the hook (M6's `ldmsg.c`), and the user hook receives the whole Q160 trap line.

### Shared and static library emission (C / C++ / Rust FFI)

29. **Library build modes.** `safec build --emit-lib=static|shared -o OUT` builds a static archive (`.a`, via `ar rcs` over the compiled unit objects, generated `sc_program_init` object, and linked runtime archive members or documented companion archives) or a shared library (`.so`, compiled with `-fPIC -fvisibility=hidden` and linked with `-shared`) without requiring `main`. `--emit-lib` is recorded in `Options` (M8's driver task `f02`).
30. **Exported-root reachability.** When `--emit-lib` is set, M6's `link_set.c` takes all `pub extern "C" fn` declarations recorded in `@cexports` of the root unit(s) as the reachability roots (instead of `main`), runs every program link check (`cnames`, `prelude`, `coherence`, `pairs`, `proofdeps`, `gate`), computes `linked = selected ∩ used`, and generates `sc_program_init` for that linked set. A library unit with zero `pub extern "C" fn` exports under `--emit-lib` is a clear diagnostic error.
31. **Symbol visibility and `SC_EXPORT`.** Generated C defines `SC_EXPORT` (`__attribute__((visibility("default")))` on GCC/Clang ELF/Mach-O, `__declspec(dllexport)` on Windows/MSVC, empty otherwise) and annotates every `pub extern "C" fn` definition and `sc_program_init` with `SC_EXPORT`. Under `--emit-lib=shared`, both generated unit `.c` files and PIC runtime archives (`build/rt/pic/libsc_*.a`, compiled with `-fPIC -fvisibility=hidden`) hide all internal `sc_*` and `libsafec` symbols; `nm -D --defined-only` on the resulting `.so` exports **only** the `pub extern "C" fn` symbols and `sc_program_init`.
32. **C/C++ header generation (`--emit-header=PATH`).** Emits a self-contained, deterministic C99 header guarded by `#ifndef`/`#define` and `#ifdef __cplusplus extern "C" { #endif`, including `<stdint.h>`, `<stdbool.h>`, `<stddef.h>`, all C-ABI `struct`/underlying-typed `enum` definitions referenced by `pub extern "C" fn` signatures (in topological dependency order), every `pub extern "C" fn` prototype, and `void sc_program_init(int argc, char **argv);`. Compatible with C99, C++ (`extern "C"`), and Rust `bindgen`.
33. **C-hosted lazy init & FFI tests.** End-to-end tests in `tests/link/lib/` build a Craft `.so` and `.a` with `--emit-header`, link and call them from (a) a C host calling `sc_program_init`, (b) a C host *not* calling `sc_program_init` (verifying lazy init of bindings on first use per `spec/bindings.md` §1.7), and (c) a C++ host (`g++`/`clang++` when present, skipped cleanly otherwise) including the generated header.

### Conformance

34. Suites `tests/link/` (multi-unit `ok_`, E214 `err_`, link `err_`, shared/static library `lib/`), `tests/runtime/` (binding tests), `tests/freestanding/` pass in `make -C compiler test`. Rows Q148, Q158, Q171, Q172 and the link parts of Q144/Q176 are named by `// q:` tags; `tests/qrows.d/m8.txt` lists `Qn due M8` for them (task i20), and `make qcheck STRICT=1 DUE=M8` passes.
35. `make -C compiler test` is green after every stage; runtime tests run under ASan+UBSan, thread tests also under TSan.

## Design / Approach

### Data flow

```
unit compile (M6 unit_compile)                         program build (M6 build/link)
  SIR -> lower_unit (in memory)                          M2 ensure_current, closure order
    sumry_note.c (M6) -> Summary per unit                 link_checks[] : cnames, prelude (M6), coherence (M8 lchk_coh.c),
       leaf uses via capmap_leaf / capmap_intrinsic       pairs (M8 lchk_pairs.c), proofdeps, gate (M7e)
       call edges with positions (g03)                    link_set.c (M6): selected ∩ used from @fnsum, capmap_leaf installed
  UP_AFTER_LOWER hook (M8 caps_unit_hook):               link_run.c (M6): archives from bindtab (M8), none stubs for
    gcuse (HIR) -> caps_close -> E214 at uses              unselected families, -u pins, libs
    reduced sets written into @fnsum (M6 writer)          ldmsg.c (M6): linker text -> E406
```

**Capability sets** are `uint32_t` bit sets over M6's `Cap` values; M8 never renumbers or redeclares `Cap`. **Closure** uses an iterative Tarjan SCC over the unit's functions; imported callees take their closed set from the imported `@fnsum`, which already holds closed sets (each unit stores the closed set of every emitted function), so the link step and other units never re-close.

**Where E214 fires.** The hook walks the program unit's functions (exempt units: decision R4-5) and every recorded edge or leaf use with its position; an edge whose callee closed set meets `~caps_selected(cfg)` is E214 at the edge position. For an instance whose capability arrives through requirement dispatch, the diagnostic moves to `Inst.at`. GC language features are checked on HIR (`gcuse.c`) independent of summaries.

**Pairing.** The thread bindings call `sc_gc_thread_register`/`unregister` through weak references (GCC/Clang `__extension__ __attribute__((weak))`, Linux ELF — a runtime-only exception to index Rule 9, which governs compiler `src/`, and clean under `-std=c99 -pedantic -Werror`); weak references do not pull archive members, so the link pins both symbols when GC and a parallel thread binding are linked (bindtab pins, applied by `link_run.c`). `sc_program_init` (M6) stays the three calls of §1.7.

### Runtime layout

```
runtime/
  include/       safec_gc.h safec_math.h safec_thread.h safec_os.h ...   (M6; safec_thread.h completed by M9.0)
  thread/common/ tcb.h impl.h prim.h + one function per file (M8, posix and c11)   [ring.c util.c sc_ring.h sc_util.h: M9, single]
  thread/posix/  prim_types.h safec_thread_conf.h prim_posix.c
  thread/c11/    prim_types.h safec_thread_conf.h prim_c11.c
  gc/boehm/      one function per file
  os/none/       (generated into $(B)/gen/none/ from safec_os.h by tools/genstub)
  math/core/     core_priv.h + CORE-MATH ports, one function per file (f64 and f32)
  math/exact/    exact operations   math/system/   forwarder template
  math/upstream/core-math/  vendored files listed in SOURCE.md, LICENSE-core-math, PROVENANCE.md
  tools/genstub.c
mk/rt_none.mk mk/rt_gc.mk mk/rt_thread.mk mk/rt_math.mk     (call M6's sc_rt_archive; explicit source lists)
```

Release archives are what the driver links; tests compile the same sources with ASan/UBSan (M6's `rt-san` convention) and, for threads, with TSan into the `_tsan` archives. Flags: M6's runtime flags, plus `-std=c11 -D_POSIX_C_SOURCE=200809L` for the thread bindings and the GC adapter, and `-O2 -ffp-contract=off -fno-builtin` for math. `tests/runtime/cc1.sh KIND FILE` (task a01) compiles one runtime source with the flags of its archive kind (`rt`, `thread` = both bindings, `thread-posix`, `thread-c11`, `gc`, `math`), so code tasks are checkable before the archive fragments exist.

**Thread binding layering.** Unchanged from the design reviewed in R4: a `prim` layer (`prim_posix.c` over `pthread_*` with `pthread_cond_clockwait` on `CLOCK_MONOTONIC`; `prim_c11.c` over `mtx_*`/`cnd_*`/`tss_*`/`thrd_*` with lazy initialisation behind a state word so that all-zero storage is valid), a task control block where every blocking wait is one function (`tcb_wait`) that registers the waited object, and cancellation that sets the flag, runs the hook once and wakes the waited object. Atomics are compiled once per width with `-DSC_W=8|16|32|64` through M6's template rule, using `__atomic_*` builtins.

**GC adapter.** `sc_gc_alloc` traps on exhaustion through M6's trap path ("out of memory"), `sc_gc_try_alloc` returns NULL, the traced pair is `GC_MALLOC_UNCOLLECTABLE`/`GC_FREE`, registration uses `GC_register_my_thread` with `GC_get_stack_base` after `GC_allow_register_threads()` in `sc_gc_init`.

**Math (CORE-MATH).** Each CORE-MATH function is one self-contained correctly rounded C file (`src/binary64/<fn>/<fn>.c`, `src/binary32/<fn>/<fn>f.c` upstream). `scripts/vendor_math.sh` fetches the pinned commit, copies exactly the files listed in `SOURCE.md` into `runtime/math/upstream/core-math/` and checks their SHA-256. Ports in `runtime/math/core/` differ from upstream only by the port rules of R25 (renaming to `sc_math_*`, internal helpers `sc_cm_*`, `core_priv.h` instead of `<math.h>`/`<fenv.h>`/`<errno.h>`, round-to-nearest only, `fma` through the exact operations, `__int128` through helpers). Because results are correctly rounded, accuracy tests compare with MPFR when present (exact equality) and with the system libm within one ulp otherwise, and the golden file is stable across compilers and targets. Exact operations are separate code (§5.2) and are built first, because the ports call `sc_math_fma`/`sc_math_fmaf`. Functions of `spec/lib/math.md` that CORE-MATH lacks at the pinned commit form the gap list of `SOURCE.md`; each gap gets one task (an own implementation from a published algorithm, correctly rounded or with its bound stated) added by the orchestrator from that list.

**Freestanding testing without a cross toolchain.** (1) M6's `arm32-none` preset drives generation, and the generated C is syntax-checked with `cc -m32 -malign-double -ffreestanding -std=c99 -fsyntax-only` or `arm-none-eabi-gcc` when present (skipped with a message otherwise); (2) a host-runnable freestanding preset `tests/freestanding/host-fs.target` (x86_64, `hosted=false`, no bindings, `c_mem=false`) builds `-ffreestanding -nostdlib -static` with a test C file defining `_start` (raw syscalls), `print_i32` and the two hooks, so examples run; (3) link failures are tested by omitting hooks.

### Parallel structure

Runtime stages (M8a–M8e) never touch compiler code; compiler stages (M8f–M8h) touch M6/M2 files only in the dedicated edit tasks listed in "Edits of other milestones' files". `mk/rt_*.mk` fragments are created after the sources they list (explicit source lists), so runtime code tasks check themselves with `tests/runtime/cc1.sh`.

## Interfaces

### Owned by M8

**`src/caps/caps.h`** (new directory; compiled into `libcomp.a` by M0's wildcard):
```c
#include "driver/sumry.h"                       /* Cap, Summary (M6) */
typedef uint32_t CapSet;
#define CAPB(c)        (1u << (c))
#define CAPS_FAMILIES  (CAPB(CAP_OS)|CAPB(CAP_FS)|CAPB(CAP_PROC)|CAPB(CAP_NET)|CAPB(CAP_TIME))
#define CAPS_TARGET_C  (CAPB(CAP_C_SETJMP)|CAPB(CAP_C_STDIO)|CAPB(CAP_C_STDLIB)|CAPB(CAP_C_TIME))
const char *cap_name(Cap c);                               /* "os" "fs" ... "c_time" */
bool        cap_parse(const char *s, size_t n, Cap *out);
CapSet      caps_selected(const TargetCfg *cfg);
Cap         capmap_leaf(const char *cname);                /* LeafCapFn for summary_set_leaf_fn; CAP_COUNT = none */
CapSet      capmap_intrinsic(uint16_t intrin_id);          /* IntrinCapFn for summary_set_intrin_fn */
typedef struct CapClose CapClose;                           /* closed sets of one unit */
CapClose   *caps_close(const Summary *unit, const Summary *const *imported, size_t nimp, Arena *a);
CapSet      caps_closed(const CapClose *cc, const char *cname);
bool        unit_exempt(const HirUnit *u);                  /* unit_in_std_dir || unit_is_compiler_provided */
void        capmsg_e214(Diags *d, Pos at, const char *item, CapSet missing, const TargetCfg *cfg); /* diag_add(E_214) + diag_note + diag_fix */
int         gcuse_check(Sema *s, const HirUnit *u, const TargetCfg *cfg, Diags *d);
int         caps_unit_hook(Session *s, const SirUnit *u, const LowerOut *lo);   /* UnitPipeFn at UP_AFTER_LOWER */
int         caps_install(Session *s);                       /* StageFn of the `caps` row: summary_set_leaf_fn, summary_set_intrin_fn, unit_pipe_hook */
```

**`src/driver/bindtab.h`**:
```c
typedef enum { BK_GC, BK_THREAD, BK_OS, BK_MATH } BindKind;
typedef struct { BindKind kind; const char *name;
                 const char *archives[3];  /* in link order, NULL-terminated */
                 const char *libs[2];      /* "-lpthread", "-lgc", "-lm" */
                 const char *pins[2];      /* symbols to pin with -Wl,-u when paired */
                 const char *conf_dir;     /* runtime/thread/posix ... for safec_thread_conf.h */ } BindDesc;
const BindDesc *bindtab_find(BindKind k, const char *name);    /* NULL: not an M8 binding (M6's rows or PATH) */
const BindDesc *bindtab_none_stubs(void);                       /* libsc_os_none.a */
```

**`src/driver/lchk_pairs.c`**: `int lchk_pairs(LinkCtx *c);` (row `pairs` of `link_checks[]`).

**`src/driver/hdr_emit.h` / `hdr_emit.c`**: `int hdr_emit_write(const LinkCtx *c, const char *out_path, Diags *d);` (emits deterministic C99/C++-guarded header for all `pub extern "C" fn` exports and their C-ABI struct/enum types).

**Runtime internals**: `runtime/thread/common/tcb.h`, `impl.h`, `prim.h` (as designed: `sc_tcb`, `tcb_self`, `tcb_cancelled`, `tcb_budget_ms`, `tcb_cancel`, `tcb_wait`; `prim_thread_start/join`, `prim_mu_*`, `prim_cv_*` with `timedwait(cv, mu, abs_ms)`, `prim_now_ms`, `prim_tls_get/set`), `runtime/thread/{posix,c11}/{prim_types.h,safec_thread_conf.h}`, `runtime/math/core/core_priv.h`, `runtime/math/names.def`.

### Edits of other milestones' files (one dedicated task each)

| File (owner) | Task | Change |
|---|---|---|
| `src/driver/sumry.h`, `sumry.c` (M6) | g03 | `summary_use_at(Summary*, Cap, Pos)`, `summary_call_at(Summary*, const char *callee, Pos)`; `typedef uint32_t (*IntrinCapFn)(uint16_t)` + `summary_set_intrin_fn`; read accessors `summary_nfn`, `summary_fn_name`, `summary_fn_own`, `summary_fn_nedges`, `summary_fn_edge`, `summary_fn_set_closed`; the `@fnsum` record gains the closed set |
| `src/lower/sumry_note.c` (M6) | g03 | pass the SIR origin position; call the intrinsic hook for `CL_INTRINSIC` callees |
| `src/driver/options.h`/`options.c`/`pipeline.c` (M0c) | f02 | M8's single driver task: `Options` M8 section, rows `--gc-binding --thread-binding --os-binding --math-binding --check-target --emit-lib --emit-header`, Stage row `caps` → `caps_install` |
| `src/driver/target_caps.c` (M6) | f04 | capability rows for `posix`, `c11`, `boehm`, `core-math`, `system` |
| `src/sema/tcfg.c` (M2), `targets/*.target` (M6) | f05 | verify `core-math|system` and default `core-math` (edit only if stale `fdlibm` remains) |
| `src/driver/lchk_coh.c` (M6 stub) | h03 | fill program check 1 |
| `src/driver/link_checks.c` (M6) | h04 | add the `pairs` row |
| `src/driver/link_run.c` (M6) | h11, j03 | archives, libs and pins from `bindtab`; `none` stubs for unselected families; `--emit-lib=static|shared` (`ar rcs` / `-fPIC -fvisibility=hidden -shared`, PIC runtime archives) |
| `src/driver/link_set.c` (M6) | j02 | exported-root reachability from `@cexports` (`pub extern "C" fn`) when `--emit-lib` is set |
| `src/lower/emit_fn.c` (M6) | j01 | emit `SC_EXPORT` macro definition and annotate `pub extern "C" fn` and `sc_program_init` |
| `src/driver/report.c` (M6) | h12 | per binding: selected, used, linked; pairing note for `PATH` |
| `runtime/include/safec_gc.h`, `safec_math.h` (M6) | a02, c01 | comments/attributes; add a missing declaration only |
| `runtime/include/safec_thread.h` (M9.0) | b03 | audit; add only a declaration M9.0 left out |

### Consumed (reconciled)

- **M0:** build layout contract (two archives, `$(B)/unit/test_X`, `make -C compiler test-unit ONLY=test_X`, `mk/<area>.mk`), `base/codes.h` (`E_214`, `E_406`, `E_506`), `diag_note`/`diag_fix`, `tests/run.sh` modes and directives, `tests/qrows.d/`.
- **M2:** `TargetCfg`/`tcfg_set` (`sema/tcfg.h`), `iface_load`, `iface_config_hash` (bindings are `TargetCfg` fields, so they are hashed there), `unit_in_std_dir`, `unit_is_compiler_provided`, `HirUnit.dynamic`, `Sema`.
- **M3:** `ty_is_gc_carrying(TyCtx*, const Type*)`, `ADF_GC_CARRYING`, `TY_*`.
- **M4:** `@sats` reader (`iface_sats.c`), `sat_overlap`, `coh_check_all`, `req_get(id)->flags & RQ_DETERMINING`, `Inst.at`.
- **M5:** `sir/intrin.h` (`IN_*`, `IntrinId`), `SirUnit`, `SirCallee` `CL_INTRINSIC`.
- **M6:** `sumry.h` (`Cap`, `Summary`, `summary_set_leaf_fn`, `@fnsum` writer/reader), `unit_pipe.h` (`unit_pipe_hook`, `UP_AFTER_LOWER`, `UnitPipeFn`, `LowerOut`), `link.h` (`LinkCtx`, `link_checks[]`, `LinkSet`), the driver files of its "To M8" list, `targets/*.target`, `mk/runtime.mk` (`sc_rt_archive`), `tests/runtime/rt.h` and `hdrcheck.sh`, `safec_trap.h` (`sc_trap_stub`), `safec_os.h`, `safec_gc.h`, `safec_math.h`, the `CC_*` family enum.
- **M9.0:** ABI-1 `safec_thread.h` (M8b needs it merged).
- **M7:** nothing; M7e fills `lchk_proofdeps.c`/`lchk_gate.c`.
## Execution plan

### Stages and order

| Stage | Content | Needs (stages) | Early start |
|---|---|---|---|
| M8a | `none` stubs (generator), Boehm GC adapter, `tests/runtime/cc1.sh` | M6r1 | – |
| M8b | thread bindings `posix` + `c11` | M8a, M9.0 | after M8a's `[scaffold]` (cc1.sh) |
| M8c | math scaffold, CORE-MATH vendoring, exact operations, `system` forwarders | M8a, M6r1 | after M8a's `[scaffold]` |
| M8d | CORE-MATH f64 ports | M8c | – |
| M8e | CORE-MATH f32 ports | M8c | – |
| M8f | binding table, M8's driver rows, `caps.h`, math binding names | M0c, M2a, M6a, M6d1 | – |
| M8g | capability analysis and E214 | M8f, M3e, M4d, M5e, M6c2, M6d2 | – |
| M8h | link checks (coherence, pairing), binding table in the link, report, multi-unit programs | M8g, M8a, M8b, M8c, M8d, M8e | code batches after M8g; tests need the runtime stages |
| M8i | freestanding suite, E214 suite, docs, Q rows | M8h, M6e | – |
| M8j | shared/static library emission (`--emit-lib`, `--emit-header`), `SC_EXPORT` visibility, C/C++/Rust FFI suite | M8h | parallel with M8i |

Order: M8a-scaffold, then {M8a rest, M8b, M8c} beside {M8f, then M8g}; then {M8d, M8e}; M8h after M8g and the runtime stages; {M8i, M8j} last.

**Critical path (one line):** M6d2/M5e → M8f → M8g scaffold (summary positions) → M8g code (capclose, capuse) → M8g test → M8h code (coherence, pairs, link_run) → M8h tests → M8i E214 and freestanding suites → review. The runtime stages are off the critical path unless the CORE-MATH gap list is long.

Conventions for every table: `done when` is a command run from the repo root; `make -C compiler test` is green at each stage end. M8 never edits the `Makefile`; each runtime area has one `mk/rt_*.mk` fragment that calls M6's `sc_rt_archive` and defines its own test target over its own test subdirectory (`tests/runtime/<area>/test_*.c`, `ONLY=` selects one). Fragments are created after the sources they list; runtime code tasks check themselves with `tests/runtime/cc1.sh`. A mechanical port task may exceed 150 lines (copy plus rename); the cap is about reasoning. `[review]` tasks read the merged stage and report; fixes are added at run time. Paths are relative to `compiler/` unless they start with `docs/` or `spec/`.

### Stage M8a: `none` stubs, GC adapter, runtime compile helper

Pool size 3. Widths: scaffold 2, code-1 4, code-2 2, test 3, review 1. (Former tasks a03, a05–a09, a13 and a19 are removed: M6 provides `rt.h`, `sc_trap_stub`, `safec_os.h` with every family and the single header check.)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE `tests/runtime/cc1.sh` (compile one runtime source or header with the flags of an archive kind: `rt` (M6's runtime flags), `thread` (each of `posix` and `c11`: `-std=c11 -D_POSIX_C_SOURCE=200809L`, `-Iruntime/thread/<binding> -Iruntime/thread/common`; a file named `atomic_*` once per `-DSC_W=8,16,32,64`), `thread-posix`, `thread-c11`, `gc` (skips with a message when `gc.h` is absent), `math` (`-O2 -ffp-contract=off -fno-builtin`); always `-Iruntime/include -Wall -Wextra -Wpedantic -Werror -c -o /dev/null`; `--self-test`) | – | `sh compiler/tests/runtime/cc1.sh --self-test` |
| a02 | scaffold | EDIT `runtime/include/safec_gc.h` (M6's; check the eight names, add comments/attributes only) | – | `sh compiler/tests/runtime/hdrcheck.sh` |
| a04 | code-1 | CREATE `runtime/tools/genstub.c` (reads the prototype lines of `runtime/include/safec_os.h`, family from the prefix table `sc_os_ sc_env_ sc_sig_ sc_stdio_`→os, `sc_fs_`, `sc_proc_`, `sc_net_`, `sc_time_`; one `.c` per function that copies the prototype and calls `sc_trap_stub("FAMILY", "FN")`; handles function-pointer parameters and `void`/pointer/`size_t` returns; writes `names.txt`) | a01 | `cc -std=c99 -Wall -Wextra -Wpedantic -Werror -fsyntax-only compiler/runtime/tools/genstub.c` |
| a10 | code-1 | CREATE `runtime/gc/boehm/gc_init.c`, `gc_thread_register.c`, `gc_thread_unregister.c` | a02 | `sh compiler/tests/runtime/cc1.sh gc compiler/runtime/gc/boehm/gc_init.c` |
| a11 | code-1 | CREATE `runtime/gc/boehm/gc_alloc.c`, `gc_try_alloc.c` (exhaustion traps through M6's trap path) | a02 | `sh compiler/tests/runtime/cc1.sh gc compiler/runtime/gc/boehm/gc_alloc.c` |
| a12 | code-1 | CREATE `runtime/gc/boehm/gc_alloc_traced.c`, `gc_try_alloc_traced.c`, `gc_free_traced.c` | a02 | `sh compiler/tests/runtime/cc1.sh gc compiler/runtime/gc/boehm/gc_free_traced.c` |
| a14 | code-2 | CREATE `mk/rt_gc.mk` (probe `gc.h` and `-lgc`; `$(call sc_rt_archive,gc_boehm,…)` with the six sources; when libgc is absent the target prints "libgc not found, skipped"; test target `test-rt-gc` over `tests/runtime/gc/`) | a10–a12 | `make -C compiler build/rt/libsc_gc_boehm.a` (or the skip line) |
| a15 | code-2 | CREATE `mk/rt_none.mk` (builds `$(B)/tools/genstub`, generates the stubs from `runtime/include/safec_os.h` into `$(B)/gen/none/`, archive `libsc_os_none.a` through `sc_rt_archive`, `names.txt`; test target `test-rt-none` over `tests/runtime/none/`) | a04 | `make -C compiler build/rt/libsc_os_none.a` |
| a16 | test | CREATE `tests/runtime/none/test_genstub.c`, `tests/runtime/none/fixtures/stubs_in.h` (function-pointer parameter, void/pointer/`size_t` returns, `const` pointers) | a15 | `make -C compiler test-rt-none ONLY=test_genstub` |
| a17 | test | CREATE `tests/runtime/none/check_cover.sh` (every prototype of `safec_os.h` has an object in `libsc_os_none.a`), `tests/runtime/none/test_none_calls.c` (one stub per family: the trap line `FN: trap: binding not selected: FAMILY`, captured with M6's `rt.h` hook) | a15 | `make -C compiler test-rt-none` |
| a18 | test | CREATE `tests/runtime/gc/test_gc_boehm.c` (alloc zeroed, uncollectable survives `GC_gcollect`, collected garbage freed (heap-size probe), registration from a raw pthread, try variants; skip without libgc) | a14 | `make -C compiler test-rt-gc` |
| a20 | review | read the stage; check names against `spec/bindings.md` §1.1, §1.5, §4 and M6's `safec_trap.h` | a16–a18 | report only |

### Stage M8b: posix and c11 thread bindings

Pool size 5. Widths: scaffold 3, scaffold-2 1, code-1 23, code-2 1, test 9, review 2. Conflicts: none, every code task owns distinct files. Code tasks check themselves with `tests/runtime/cc1.sh`; the archive fragment (b04) comes after them. M8 owns `runtime/thread/common/{tcb.h,impl.h,prim.h}` and the sources below; M9's `common/{ring,util}.c`, `sc_ring.h`, `sc_util.h` are not in M8's archives.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE `runtime/thread/common/tcb.h`, `impl.h` (`sc_mutex_impl`, `sc_rwlock_impl`, `sc_cond_impl`, `sc_scope_impl`, `sc_task_impl`; all-zero valid), `prim.h` (declarations of Interfaces) | a01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/tcb.h` |
| b02 | scaffold-2 | CREATE `runtime/thread/posix/prim_types.h`, `posix/safec_thread_conf.h`, `c11/prim_types.h`, `c11/safec_thread_conf.h` (sizes generous, checked in b28) | b01 | `sh compiler/tests/runtime/hdrcheck.sh` |
| b03 | scaffold | EDIT `runtime/include/safec_thread.h` (M9.0's ABI-1; audit only, against `spec/bindings.md` §2.2–§2.4: select arm struct, `SC_SELECT_*`, condvar, fence, hooks, `SC_*_INIT`; include `safec_thread_conf.h`) | – | `cc -std=c99 -pedantic -Wall -Wextra -Werror -fsyntax-only -Iruntime/thread/posix -x c runtime/include/safec_thread.h` |
| b04 | code-2 | CREATE `mk/rt_thread.mk` (`$(call sc_rt_archive,thread_posix,…)` and `thread_c11` with explicit source lists: M8's `common/*.c` plus `posix/prim_posix.c` or `c11/prim_c11.c`; atomics through M6's `SC_W` template rule; TSan archives `thread_posix_tsan`, `thread_c11_tsan`; test target `test-rt-thread` that builds every `tests/runtime/thread/test_*.c` once per binding (`ONLY=` selects one, `TSAN=1` links the TSan archives), links `-lpthread`) | b06–b28 | `make -C compiler build/rt/libsc_thread_posix.a build/rt/libsc_thread_c11.a` |
| b05 | scaffold | CREATE `tests/runtime/thread/threadrt.h` (raw thread spawn helper, barrier, event, deadline helper; uses M6's `tests/runtime/rt.h`) | a01 | `cc -std=c11 -fsyntax-only -Icompiler/tests/runtime -x c compiler/tests/runtime/thread/threadrt.h` |
| b06 | code-1 | CREATE `thread/common/tcb.c` (`tcb_self`, `tcb_cancelled`, `tcb_budget_ms`, `tcb_cancel`) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/tcb.c` |
| b07 | code-1 | CREATE `thread/common/blocking.c` (`tcb_wait`) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/blocking.c` |
| b08 | code-1 | CREATE `thread/common/init.c` (`sc_thread_init`: main tcb, weak GC registration), `thread/common/abi.c` (`const int sc_thread_abi_1 = 1;`) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/init.c` |
| b09 | code-1 | CREATE `thread/common/scope_enter.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/scope_enter.c` |
| b10 | code-1 | CREATE `thread/common/scope_cancel.c` (fires hooks of tasks in the scope and nested scopes) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/scope_cancel.c` |
| b11 | code-1 | CREATE `thread/common/scope_exit.c` (joins every child, never cancellable) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/scope_exit.c` |
| b12 | code-1 | CREATE `thread/common/task_start.c` (thread entry wrapper: GC registration, slot destructor, completion signal; `SC_NOMEM` on failure) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/task_start.c` |
| b13 | code-1 | CREATE `thread/common/task_join.c`, `task_cancel.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/task_join.c` |
| b14 | code-1 | CREATE `thread/common/checkpoint.c`, `sleep_ms.c` (deadlines are lazy, decision R5-10: observed at the next wait or checkpoint, hooks do not fire at expiry) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/checkpoint.c` |
| b15 | code-1 | CREATE `thread/common/mutex_lock.c`, `mutex_lock_nc.c`, `mutex_trylock.c`, `mutex_unlock.c`, `mutex_destroy.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/mutex_lock.c` |
| b16 | code-1 | CREATE `thread/common/rwlock_read.c`, `rwlock_read_nc.c`, `rwlock_try_read.c`, `rwlock_read_unlock.c` (writer preference, non-reentrant) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/rwlock_read.c` |
| b17 | code-1 | CREATE `thread/common/rwlock_write.c`, `rwlock_write_nc.c`, `rwlock_try_write.c`, `rwlock_write_unlock.c`, `rwlock_destroy.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/rwlock_write.c` |
| b18 | code-1 | CREATE `thread/common/cond_wait.c`, `cond_wait_timeout.c`, `cond_notify_one.c`, `cond_notify_all.c`, `cond_destroy.c` (mutex binding, misuse trap) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/cond_wait.c` |
| b19 | code-1 | CREATE `thread/common/atomic_fence.c`, `atomic_load.c`, `atomic_store.c`, `atomic_swap.c` (templates over `SC_W`) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/atomic_fence.c` |
| b20 | code-1 | CREATE `thread/common/atomic_cas.c`, `atomic_is_lock_free.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/atomic_cas.c` |
| b21 | code-1 | CREATE `thread/common/atomic_fetch_add.c`, `_sub.c`, `_and.c`, `_or.c`, `_xor.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/atomic_fetch_add.c` |
| b22 | code-1 | CREATE `thread/common/chan_new.c`, `chan_free.c`, `chan_close.c`, `chan_send.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/chan_new.c` |
| b23 | code-1 | CREATE `thread/common/chan_recv.c`, `chan_try_recv.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/chan_recv.c` |
| b24 | code-1 | CREATE `thread/common/select.c` (`sc_select`, `SC_SELECT_*`) | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/select.c` |
| b25 | code-1 | CREATE `thread/common/task_cancelled.c`, `task_budget_ms.c`, `task_on_cancel.c`, `task_off_cancel.c`, `task_slot.c`, `task_slot_dtor.c` | b01 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/task_cancelled.c` |
| b26 | code-1 | CREATE `thread/posix/prim_posix.c` | b01, b02 | `sh compiler/tests/runtime/cc1.sh thread-posix compiler/runtime/thread/posix/prim_posix.c` |
| b27 | code-1 | CREATE `thread/c11/prim_c11.c` (lazy init behind a state word) | b01, b02 | `sh compiler/tests/runtime/cc1.sh thread-c11 compiler/runtime/thread/c11/prim_c11.c` |
| b28 | code-1 | CREATE `thread/common/size_chk.c` (compile-time `sizeof(impl) <= SC_*_SIZE` for every storage type, both bindings) | b01, b02 | `sh compiler/tests/runtime/cc1.sh thread compiler/runtime/thread/common/size_chk.c` |
| b29 | test | CREATE `tests/runtime/thread/test_thread_scope.c` (scope enter/exit/join, child cancel, nested scopes, cancel order) | b06–b13, b04 | `make -C compiler test-rt-thread ONLY=test_thread_scope` |
| b30 | test | CREATE `tests/runtime/thread/test_thread_deadline.c` (scope deadline, `sleep_ms` woken by cancel, `budget_ms`) | b06–b14, b04 | `make -C compiler test-rt-thread ONLY=test_thread_deadline` |
| b31 | test | CREATE `tests/runtime/thread/test_thread_locks.c` (mutex contention, `_nc`, trylock `SC_BUSY`, rwlock writer preference and `try_read` while a writer waits) | b15–b17, b04 | `make -C compiler test-rt-thread ONLY=test_thread_locks` |
| b32 | test | CREATE `tests/runtime/thread/test_thread_cond.c` (wait, timeout, cancel, first-mutex binding trap, notify one/all) | b15, b18, b04 | `make -C compiler test-rt-thread ONLY=test_thread_cond` |
| b33 | test | CREATE `tests/runtime/thread/test_thread_atomic.c` (all widths and ops, CAS failure writes expected, 4-thread stress, fence) | b19–b21, b04 | `make -C compiler test-rt-thread ONLY=test_thread_atomic` |
| b34 | test | CREATE `tests/runtime/thread/test_thread_chan.c` (bounded and rendezvous send/recv, close, drain with `try_recv`, `sc_select` recv/send arms, timeout, default, cancel) | b22–b24, b04 | `make -C compiler test-rt-thread ONLY=test_thread_chan` |
| b35 | test | CREATE `tests/runtime/thread/test_thread_hooks.c` (hook called exactly once, already-cancelled returns `SC_CANCELLED` without registering, `off_cancel` waits for a running hook, slot initially NULL, slot destructor once per task) | b25, b04 | `make -C compiler test-rt-thread ONLY=test_thread_hooks` |
| b36 | test | CREATE `tests/runtime/thread/test_thread_zero.c` (all-zero storage valid for each type, `SC_*_INIT` equal to zero, destroy of a never-used object, ABI marker, capability macros, `posix`: `PTHREAD_MUTEX_INITIALIZER` is all zero) | b28, b04 | `make -C compiler test-rt-thread ONLY=test_thread_zero` |
| b37 | test | CREATE `tests/runtime/thread/test_thread_gc.c` (threads from `sc_task_start` allocate with libgc while another thread collects; skip without libgc) | b12, b04, a14 | `make -C compiler test-rt-thread ONLY=test_thread_gc` |
| b38 | review | read; run `make -C compiler test-rt-thread TSAN=1` | b29–b37 | report only |
| b39 | review | compare posix and c11 behaviours, `spec/bindings.md` §2.4 line by line | b29–b37 | report only |


### Stage M8c: math scaffold, CORE-MATH vendoring, exact operations, `system` forwarders

Pool size 5. Widths: scaffold-0 1, scaffold 3, scaffold-2 1, code-1 15, code-2 1, test 5, review 1. The exact operations come first because the CORE-MATH ports call `sc_math_fma`/`sc_math_fmaf` (R25). Files under `runtime/math/exact/`: each exact task creates `NAME.c` and `NAMEf.c`, plain C99, no libm, no fenv, round-to-nearest.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c00 | scaffold-0 | CREATE `runtime/math/SOURCE.md`: the decision (CORE-MATH, MIT, approved by the user, R4-1), the pinned upstream commit and URL, for each of the 46 names the upstream file (`src/binary64/…`, `src/binary32/…`) and the features it uses (`fma`, `__int128`, rounding-mode or `fenv` code, `<math.h>` constants, tables), the **gap list** (names absent at the pinned commit; one own-implementation task per gap is added by the orchestrator), the port rules of R25 | – | `test -s compiler/runtime/math/SOURCE.md` |
| c01 | scaffold | EDIT `runtime/include/safec_math.h` (M6's; add a missing declaration only, f64+f32, exact set) | – | `sh compiler/tests/runtime/hdrcheck.sh` |
| c02 | scaffold | CREATE `runtime/math/core/core_priv.h` (bit access `asuint64`/`asdouble`/`asuint`/`asfloat` through unions; `sc_u128` helpers (mul, add, shift, compare) used when `__SIZEOF_INT128__` is absent, `unsigned __int128` otherwise; `CM_FMA`/`CM_FMAF` → `sc_math_fma`/`sc_math_fmaf`; round-to-nearest assumed; no `<math.h>`, `<fenv.h>`, `<errno.h>`), `runtime/math/names.def` (the 23 names with arity and upstream family) | – | `sh compiler/tests/runtime/cc1.sh math compiler/runtime/math/core/core_priv.h` |
| c04 | scaffold | CREATE `runtime/math/system/fwd.c.in` (template of one forwarder `sc_math_NAME` → `NAME`) | – | `test -s compiler/runtime/math/system/fwd.c.in` |
| c03 | scaffold-2 | CREATE `scripts/vendor_math.sh` (fetch the pinned commit, copy exactly the files listed in `SOURCE.md`, SHA-256 check; `--verify` works offline), `runtime/math/upstream/core-math/*`, `runtime/math/LICENSE-core-math`, `runtime/math/PROVENANCE.md` (commit, URL, hashes) | c00 | `sh compiler/scripts/vendor_math.sh --verify` |
| c05 | code-1 | `exact/sqrt.c`, `sqrtf.c` (bit-by-bit correctly rounded integer algorithm) | c01 | `sh compiler/tests/runtime/cc1.sh math compiler/runtime/math/exact/sqrt.c` |
| c06 | code-1 | `exact/fabs.c`, `fabsf.c`, `copysign.c`, `copysignf.c` | c01 | likewise on `fabs.c` |
| c07 | code-1 | `exact/floor.c`, `floorf.c` | c01 | likewise |
| c08 | code-1 | `exact/ceil.c`, `ceilf.c` | c01 | likewise |
| c09 | code-1 | `exact/trunc.c`, `truncf.c` | c01 | likewise |
| c10 | code-1 | `exact/round.c`, `roundf.c` (halfway away from zero) | c01 | likewise |
| c11 | code-1 | `exact/round_even.c`, `round_evenf.c` | c01 | likewise |
| c12 | code-1 | `exact/fmod.c`, `fmodf.c` (exact, integer shift-subtract) | c01 | likewise |
| c13 | code-1 | `exact/fmin.c`, `fminf.c`, `fmax.c`, `fmaxf.c` (IEEE 754-2019 `minimumNumber`/`maximumNumber`, `-0 < +0`, NaN ignored) | c01 | likewise |
| c14 | code-1 | `exact/fma.c` (exact via 128-bit integer significand arithmetic, one rounding; uses `core_priv.h` `sc_u128`) | c01, c02 | likewise |
| c15 | code-1 | `exact/fmaf.c` (exact; no double rounding through `double`) | c01 | likewise |
| c16 | code-1 | `exact/ldexp.c`, `ldexpf.c` (one rounding when the result is subnormal) | c01 | likewise |
| c17 | code-1 | `exact/frexp.c`, `frexpf.c` (zero, infinity, NaN give `(x, 0)`) | c01 | likewise |
| c18 | code-1 | `exact/modf.c`, `modff.c` | c01 | likewise |
| c19 | code-1 | CREATE `tests/runtime/math/math_ref.h` (deterministic corpus generator, ulp distance, optional MPFR reference behind `HAVE_MPFR`), `tests/runtime/math/math_exact_ref.h` (integer reference for the exact operations) | c01 | `cc -std=c99 -fsyntax-only -x c compiler/tests/runtime/math/math_ref.h` |
| c20 | code-2 | CREATE `mk/rt_math.mk` (archives `math_exact` from `runtime/math/exact/*.c`, `math_system` generated from `names.def` and `fwd.c.in` into `$(B)/gen/math/`, `math_core` from `runtime/math/core/*.c` (wildcard inside the archive's own directory, so M8d and M8e add files without editing the fragment); MPFR probe; test target `test-rt-math` over `tests/runtime/math/`; targets `check-math-pure`, `check-math-det`) | c05–c19 | `make -C compiler build/rt/libsc_math_exact.a build/rt/libsc_math_system.a` |
| c21 | test | CREATE `tests/runtime/math/test_exact_round.c` (floor ceil trunc round round_even, signed zeros, ties, huge values) | c20 | `make -C compiler test-rt-math ONLY=test_exact_round` |
| c22 | test | CREATE `tests/runtime/math/test_exact_arith.c` (sqrt, fmod, fma, fmaf, ldexp, frexp, modf on the corpus, bit exact) | c20 | `make -C compiler test-rt-math ONLY=test_exact_arith` |
| c23 | test | CREATE `tests/runtime/math/test_exact_minmax.c` (fmin/fmax/copysign/fabs incl. NaN and zeros) | c20 | `make -C compiler test-rt-math ONLY=test_exact_minmax` |
| c24 | test | CREATE `tests/runtime/math/test_math_system.c` (forwarders agree bit for bit with libm; exported names) | c20 | `make -C compiler test-rt-math ONLY=test_math_system` |
| c25 | test | CREATE `tests/runtime/math/check_math_pure.sh` (`nm -u` of `libsc_math_exact.a` empty; undefined symbols of `libsc_math_core.a` only members of the exact archive; no `fenv`/`errno`; one function per object), `tests/runtime/math/check_math_det.sh PREC` (golden test of precision 64 or 32 built at `-O0 -O2 -O3` and with clang if present: identical output) | c20 | `make -C compiler check-math-pure` |
| c26 | review | exact operations against `spec/bindings.md` §5.2 and `spec/lib/math.md`; `SOURCE.md` complete; licence notices kept | c21–c25 | report only |

### Stage M8d: CORE-MATH f64 ports

Pool size 5. Widths: code-1 11, test 3, review 1. Needs M8c merged. One task per function family; each ports the CORE-MATH binary64 files of its family from `runtime/math/upstream/core-math/` to `runtime/math/core/NAME.c` under the port rules of R25 (internal helpers `sc_cm_*`, tables in the same file).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | code-1 | `core/exp.c`, `exp2.c`, `expm1.c` | c02, c03 | `sh compiler/tests/runtime/cc1.sh math compiler/runtime/math/core/exp.c` |
| d02 | code-1 | `core/log.c`, `log2.c` | c02, c03 | likewise on `log.c` |
| d03 | code-1 | `core/log10.c`, `log1p.c` | c02, c03 | likewise |
| d04 | code-1 | `core/pow.c` (special cases of `spec/lib/math.md`, Annex F.9.4.4) | c02, c03 | likewise |
| d05 | code-1 | `core/cbrt.c`, `hypot.c` | c02, c03 | likewise |
| d06 | code-1 | `core/atan.c`, `atan2.c` | c02, c03 | likewise |
| d07 | code-1 | `core/asin.c`, `acos.c` | c02, c03 | likewise |
| d08 | code-1 | `core/sin.c`, `cos.c` (argument reduction inside each file, as upstream) | c02, c03 | likewise |
| d09 | code-1 | `core/tan.c` | c02, c03 | likewise |
| d10 | code-1 | `core/sinh.c`, `cosh.c`, `tanh.c` | c02, c03 | likewise |
| d11 | code-1 | `core/asinh.c`, `acosh.c`, `atanh.c` | c02, c03 | likewise |
| d12 | test | CREATE `tests/runtime/math/test_core_f64_acc.c` (corpus: equal to MPFR's correctly rounded value when MPFR is present; within one ulp of the system libm otherwise) | d01–d11, c19 | `make -C compiler test-rt-math ONLY=test_core_f64_acc` |
| d13 | test | CREATE `tests/runtime/math/test_core_f64_special.c` (every special-value sentence of `spec/lib/math.md`: pow/atan2/hypot/log/exp/trig/hyperbolic edges, signed zeros, NaN, subnormals) | d01–d11 | `make -C compiler test-rt-math ONLY=test_core_f64_special` |
| d14 | test | CREATE `tests/runtime/math/mkgolden.c`, `tests/runtime/math/golden/math_f64.txt` (hex bit patterns for a fixed corpus), `tests/runtime/math/test_core_f64_golden.c` | d01–d11 | `make -C compiler test-rt-math ONLY=test_core_f64_golden && sh compiler/tests/runtime/math/check_math_det.sh 64` |
| d15 | review | ports against upstream and the port rules; `check-math-pure` | d12–d14 | report only |

### Stage M8e: CORE-MATH f32 ports

Pool size 5. Widths: code-1 11, test 3, review 1. Needs M8c merged; runs beside M8d. Same rules, binary32 sources, files `runtime/math/core/NAMEf.c`.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e01 | code-1 | `core/expf.c`, `exp2f.c`, `expm1f.c` | c02, c03 | `sh compiler/tests/runtime/cc1.sh math compiler/runtime/math/core/expf.c` |
| e02 | code-1 | `core/logf.c`, `log2f.c` | c02, c03 | likewise |
| e03 | code-1 | `core/log10f.c`, `log1pf.c` | c02, c03 | likewise |
| e04 | code-1 | `core/powf.c` | c02, c03 | likewise |
| e05 | code-1 | `core/cbrtf.c`, `hypotf.c` | c02, c03 | likewise |
| e06 | code-1 | `core/atanf.c`, `atan2f.c` | c02, c03 | likewise |
| e07 | code-1 | `core/asinf.c`, `acosf.c` | c02, c03 | likewise |
| e08 | code-1 | `core/sinf.c`, `cosf.c` | c02, c03 | likewise |
| e09 | code-1 | `core/tanf.c` | c02, c03 | likewise |
| e10 | code-1 | `core/sinhf.c`, `coshf.c`, `tanhf.c` | c02, c03 | likewise |
| e11 | code-1 | `core/asinhf.c`, `acoshf.c`, `atanhf.c` | c02, c03 | likewise |
| e12 | test | CREATE `tests/runtime/math/test_core_f32_acc.c` (exhaustive over all 2^32 inputs against MPFR when present and `SC_MATH_EXHAUSTIVE=1`; corpus otherwise) | e01–e11, c19 | `make -C compiler test-rt-math ONLY=test_core_f32_acc` |
| e13 | test | CREATE `tests/runtime/math/test_core_f32_special.c` | e01–e11 | `make -C compiler test-rt-math ONLY=test_core_f32_special` |
| e14 | test | CREATE `tests/runtime/math/mkgolden32.c`, `tests/runtime/math/golden/math_f32.txt`, `tests/runtime/math/test_core_f32_golden.c` | e01–e11 | `make -C compiler test-rt-math ONLY=test_core_f32_golden && sh compiler/tests/runtime/math/check_math_det.sh 32` |
| e15 | review | ports against upstream; every f32 result correctly rounded (Open question 12 decided) | e12–e14 | report only |

### Stage M8f: binding table, driver rows, `caps.h`, math binding names

Pool size 3. Widths: scaffold 1, scaffold-2 1, code-1 3, test 3, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| f01 | scaffold | CREATE `src/driver/bindtab.h`, `src/caps/caps.h` (Interfaces), `src/caps/caps_install.c` (stub returning 0; M8g fills it) | – | `make -C compiler` |
| f02 | scaffold-2 | M8's single driver task: EDIT `src/driver/options.h` (M8's marked `Options` section), `options.c` (rows `--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding` through M2's `tcfg_set` keys; `--check-target FILE` loading the file with M6's `target_load` and printing the result; `--emit-lib=static|shared`; `--emit-header=PATH`), `pipeline.c` (Stage row `caps` → `caps_install`) | f01 | `make -C compiler && compiler/build/safec --check-target compiler/targets/linux-x86_64.target` |
| f03 | code-1 | CREATE `src/driver/bindtab.c` (rows of R16, `bindtab_none_stubs`) | f01 | `make -C compiler` |
| f04 | code-1 | EDIT `src/driver/target_caps.c` (M6's; capability rows for thread `posix`, `c11`, GC `boehm`, math `core-math`, `system`, read from the binding conf headers where they exist) | f01 | `make -C compiler` |
| f05 | code-1 | VERIFY/EDIT `src/sema/tcfg.c` (M2's) and `targets/linux-x86_64.target`, `linux-aarch64.target`, `arm32-none.target` (M6's): ensure math values are `core-math` and `system` (default `core-math`, `fdlibm` rejected per Q187) | – | `make -C compiler` |
| f06 | test | CREATE `tests/unit/test_bindtab.c` (rows, archive order, pins, `none` stubs) | f03 | `make -C compiler test-unit ONLY=test_bindtab` |
| f07 | test | CREATE `tests/unit/test_has_matrix.c` (each `HAS_*` constant for each preset × binding combination against `spec/lib/target.md` §3) | f04, f05 | `make -C compiler test-unit ONLY=test_has_matrix` |
| f08 | test | CREATE `tests/driver/check_target.sh` (the three presets load with `math = core-math`; `--math-binding=fdlibm` and an unknown binding name are rejected; options override the preset) | f02, f05 | `sh compiler/tests/driver/check_target.sh` |
| f09 | review | read; binding table against `spec/bindings.md` §1.6–§1.7 | f06–f08 | report only |

### Stage M8g: capability analysis and E214

Pool size 4. Widths: scaffold 3, code-1 7, code-2 4, test 5, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| g01 | scaffold | CREATE `tests/link/README`, `tests/link/mode` (`run`), directories `tests/link/home/std/`, `tests/link/cases/` | – | `ls compiler/tests/link/home` |
| g02 | scaffold | CREATE `tests/unit/capfix.h` (hand-built `Summary` fixtures: chains, cycles, imported records) | – | `make -C compiler` |
| g03 | scaffold | EDIT M6's `src/driver/sumry.h`, `sumry.c`, `src/driver/sci_fnsum.c`, `src/lower/sumry_note.c` (the additions of "Edits of other milestones' files": positions on uses and edges, `summary_set_intrin_fn`, read accessors, closed set in the `@fnsum` record; `sumry_note.c` passes the SIR origin position and calls the intrinsic hook for `CL_INTRINSIC` callees) | – | `make -C compiler test` |
| g04 | code-1 | CREATE `src/caps/caps.c` (`cap_name`, `cap_parse`, `caps_selected`) | f01 | `make -C compiler` |
| g05 | code-1 | CREATE `src/caps/capmap.c` (`capmap_leaf` prefix and exact libc tables, `capmap_intrinsic` over M5's `IN_*` rows; data-driven) | f01 | `make -C compiler` |
| g06 | code-1 | CREATE `src/caps/capmsg.c` (E214 text: item, capability, option or target key; `diag_note`, `diag_fix`) | f01 | `make -C compiler` |
| g07 | code-1 | CREATE `src/caps/exempt.c` (`unit_exempt`) | f01 | `make -C compiler` |
| g08 | code-1 | CREATE `src/caps/capclose.c` (`caps_close`, `caps_closed`: iterative Tarjan SCC over the unit's summary, imported closed sets) | g03 | `make -C compiler` |
| g09 | code-1 | CREATE `src/caps/capuse.c` (E214 over the program unit's uses and edges; `Inst.at` for dispatched capabilities; family E214 wins over target E214; reduced closed sets after reporting) | g03 | `make -C compiler` |
| g10 | code-1 | CREATE `src/caps/gcuse.c` (`gc(T)`, `gc.*`, `ADF_GC_CARRYING` types, `pragma(dynamic)`; first use per unit; fix-it `--gc-binding=boehm`) | f01 | `make -C compiler` |
| g11 | code-2 | EDIT `src/caps/caps_install.c` (install `capmap_leaf`, `capmap_intrinsic`, `unit_pipe_hook(UP_AFTER_LOWER, caps_unit_hook)`); CREATE `src/caps/caps_hook.c` (`caps_unit_hook`: `gcuse_check`, `caps_close`, `capuse`, write closed sets back with `summary_fn_set_closed`) | g04–g10 | `make -C compiler test` |
| g12 | code-2 | CREATE `tests/link/home/std/os.sc`, `std/cli.sc` (fixture units: `args`, `cwd`, `parse` without capability, `parse_or_exit` calling `os.args`) | g01 | `SAFEC_HOME=compiler/tests/link/home compiler/build/safec compile compiler/tests/link/home/std/cli.sc` |
| g13 | code-2 | CREATE `tests/link/home/std/fs.sc`, `std/proc.sc`, `std/net.sc`, `std/time.sc` (one function each calling an `extern "C"` `sc_<family>_*` symbol; a generic wrapper; a function returning a function value) | g01 | likewise on `fs.sc` |
| g14 | code-2 | CREATE `tests/link/home/std/io.sc` (`println` through `fwrite`: `c_stdio`), `std/cjmp.sc` (`setjmp` through `extern "C"`: `c_setjmp`), `std/lang.sc` (`exit`: `c_stdlib`; `clock`: `c_time`), `std/gcuse.sc` (a function using `gc.new`) | g01 | likewise on `io.sc` |
| g15 | test | CREATE `tests/unit/test_caps.c` (names, parse, `caps_selected` per preset) | g04 | `make -C compiler test-unit ONLY=test_caps` |
| g16 | test | CREATE `tests/unit/test_capmap.c` (prefix and exact tables, `sc_stdio_lock`, libc names, intrinsic rows, unknown → none) | g05 | `make -C compiler test-unit ONLY=test_capmap` |
| g17 | test | CREATE `tests/unit/test_capclose.c` (chain, diamond, self and mutual recursion SCC, imported summary, unknown callee; uses `capfix.h`) | g08, g02 | `make -C compiler test-unit ONLY=test_capclose` |
| g18 | test | CREATE `tests/link/cases/err_E214_fs_none.sc`, `err_E214_gc_new_none.sc`, `ok_import_only_none.sc` (smoke set; the full suite is M8i) | g11, g12–g14 | `sh compiler/tests/run.sh link` |
| g19 | test | CREATE `tests/link/cases/ok_cli_parse_none.sc`, `err_E214_cli_parse_or_exit_none.sc` (library exemption: error at the user's call, none inside `std/cli`) | g11, g12 | `sh compiler/tests/run.sh link` |
| g20 | review | read; check R2–R11 | g15–g19 | report only |

### Stage M8h: link checks, binding table in the link, report, multi-unit programs

Pool size 4. Widths: scaffold 2, code-1 4, test 7, review 2. Code needs M8g; the end-to-end tests need M8a–M8e merged.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| h01 | scaffold | CREATE `tests/link/multi/README`, `tests/link/multi/lib/` (wrapper library `shapes.sc`, `geom.sc`), `tests/link/multi/p1/` (units `main.sc`, `util.sc`, `types.sc`) | – | `ls compiler/tests/link/multi` |
| h02 | scaffold | CREATE `tests/link/tools/mkhand.sh` (copies compiled `.sci`, edits `@sats` records for hand-assembled link failures), `tests/link/tools/nmcheck.sh` (`nm` presence/absence assertions) | – | `sh compiler/tests/link/tools/nmcheck.sh --self-test` |
| h03 | code-1 | EDIT `src/driver/lchk_coh.c` (M6's stub: read `@sats` of every unit through M4's reader; `coh_check_all`/`sat_overlap` across units; E506 naming both satisfactions and units) | – | `make -C compiler` |
| h04 | code-1 | CREATE `src/driver/lchk_pairs.c` (pairing table, `PATH` not checked); EDIT `src/driver/link_checks.c` (M6's; add the `pairs` row) | f03 | `make -C compiler` |
| h05 | code-1 | EDIT `src/driver/link_run.c` (M6's; archives, libraries and `-Wl,-u` pins from `bindtab` for the linked M8 bindings; `libsc_os_none.a` for unselected families) | f03 | `make -C compiler` |
| h06 | code-1 | EDIT `src/driver/report.c` (M6's; per binding: selected, used, linked; the `PATH` pairing note) | f03 | `make -C compiler` |
| h07 | test | CREATE `tests/unit/test_pairs.c` (table with an injected incompatible row: E406 naming both) | h04 | `make -C compiler test-unit ONLY=test_pairs` |
| h08 | test | CREATE `tests/unit/test_lchk_coh.c` (two hand-made `@sats` sections: overlap gives E506, disjoint passes, lifetimes ignored, determining requirements by first argument) | h03 | `make -C compiler test-unit ONLY=test_lchk_coh` |
| h09 | test | CREATE `tests/link/cases/ok_multi_p1.sh` (three units, a generic instantiated in two units, the wrapper library through `-I`; runs and checks output) | h01, h03–h06 | `sh compiler/tests/run.sh link` |
| h10 | test | CREATE `tests/link/cases/err_E506_hand.sh` (hand-assembled overlap), `err_E406_dupname.sh` (two units exporting one extern name) | h02, h03 | `sh compiler/tests/run.sh link` |
| h11 | test | CREATE `tests/link/cases/ok_linked_set.sh` (four programs: everything selected and nothing used; foreign `sc_mutex_lock` use; `gc.new` with `boehm`; `sc_os_cwd` use; `nm` assertions; run the binary) | h02, h05 | `sh compiler/tests/run.sh link` |
| h12 | test | CREATE `tests/link/cases/ok_math_bindings.sh` (`sc_math_sin` and friends under `--math-binding=core-math` and `system`; the `core-math` binary does not depend on libm (`ldd`); outputs equal where libm is correctly rounded for the corpus) | h05 | `sh compiler/tests/run.sh link` |
| h13 | test | CREATE `tests/link/cases/ok_pairing.sh` (`posix`×`boehm` links with both pins present, a task allocating from a registered thread works) | h04, h05 | `sh compiler/tests/run.sh link` |
| h14 | review | read; run `make -C compiler test` and the link suite twice (determinism) | h07–h13 | report only |
| h15 | review | compare against `spec/modules-and-tooling.md` §5 "Program checks" and "Producing the executable" | h07–h13 | report only |

### Stage M8i: freestanding suite, E214 suite, docs, Q rows

Pool size 3. Widths: scaffold 2, test 15, test-2 1, review 2. (Former tasks i03/i04 are removed: the freestanding link is M6's `link_run.c`.)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| i01 | scaffold | CREATE `tests/freestanding/host-fs.target`, `tests/freestanding/rt_x86_64.c` (`_start`, raw `write`/`exit_group` syscalls, `print_i32`, `sc_platform_trap` writing the line to fd 2, `sc_platform_abort` exiting 134), `tests/freestanding/run.sh` (build one example with the preset, run, compare) | – | `sh compiler/tests/freestanding/run.sh --self-test` |
| i02 | scaffold | CREATE `tests/freestanding/hooks_user.c` (hooks that record the message into a buffer printed at abort) | – | `cc -std=c99 -ffreestanding -fsyntax-only compiler/tests/freestanding/hooks_user.c` |
| i05 | test | CREATE `tests/freestanding/cases/ok_print.sh` (`spec/examples/print.sc` with `print_i32` from `rt_x86_64.c`; output `84` `7` `168`) | i01 | `sh compiler/tests/freestanding/run.sh ok_print` |
| i06 | test | CREATE `tests/freestanding/cases/ok_mmio.sh` (`book/examples/ch-12/unsafe_mmio.sc`; exit status 42) | i01 | likewise |
| i07 | test | CREATE `tests/freestanding/cases/trap_bounds.sh`, `trap_explicit.sh`, `trap_div_zero.sh` (the user hook receives the whole Q160 line ending in `\n`; no drop or `defer` ran after) | i01, i02 | likewise |
| i08 | test | CREATE `tests/freestanding/cases/err_E406_no_hook.sh` (link without `sc_platform_trap`: E406 naming the hook) | i01 | likewise |
| i09 | test | CREATE `tests/freestanding/cases/ok_memstar.sh` (struct copy, array init, `c_mem=false`: `libsc_mem.a` members linked, no libc `mem*`; with `c_mem=true` not linked) | i01 | likewise |
| i10 | test | CREATE `tests/freestanding/cases/ok_math_fs.sh` (`sc_math_*` calls with `core-math` and the exact operations in a `-nostdlib` binary; bit patterns equal to the golden files) | i01 | likewise |
| i11 | test | CREATE `tests/freestanding/cases/ok_cli_import.sh` (imports fixture `std/cli`, calls only `parse`; `--os-binding=none`; nothing of the OS family linked) | i01 | likewise |
| i12 | test | CREATE `tests/freestanding/cases/nolibc.sh` (`nm -u` of every final object and linked member of the above is empty, or only `memcpy memmove memset memcmp` when `c_mem=true`) | i01 | likewise |
| i13 | test | CREATE `tests/freestanding/arm32_syntax.sh` (generate C for the examples with `arm32-none`; `cc -m32 -malign-double -ffreestanding -std=c99 -Wall -Wextra -pedantic -Werror -fsyntax-only`, or `arm-none-eabi-gcc` when found; prints "skipped" if neither works) | i01 | `sh compiler/tests/freestanding/arm32_syntax.sh` |
| i14 | test | CREATE `tests/link/cases/err_E214_{os_args,os_cwd,fs_read_dir,proc_spawn,net_connect,time_now}_none.sc` (one per family, `// expect: E214 line N`) | – | `sh compiler/tests/run.sh link` |
| i15 | test | CREATE the depth matrix of R5 for two families (`os`, `fs`): `err_E214_{os,fs}_{helper,generic_instance,fn_value,two_units}_none.sc` (eight) and `ok_no_cascade.sc` (one report per use) | – | likewise |
| i16 | test | CREATE `tests/link/cases/err_E214_{setjmp,stdio,stdlib_exit,time_clock}_nocap.sc` (target field false), `ok_c_mem_false.sc`, `err_E214_family_wins.sc` (R9) | – | likewise |
| i17 | test | CREATE `tests/link/cases/err_E214_{gc_type,gc_new,gc_zeroed,gc_try_new,gc_from_box,Dyn,pragma_dynamic}_gcnone.sc` (seven), `err_E214_gc_two_units.sh` (one report per unit), `ok_gc_boehm_use.sc`, `ok_has_gc_branch.sc` (untaken `when (target.HAS_GC)`) | – | likewise |
| i18 | test | CREATE `tests/link/cases/ok_has_constants.sh` (prints `HAS_*` per preset and binding; compares with `spec/lib/target.md` §3) | – | likewise |
| i19 | test | CREATE `docs/caps.md` (capability bits in `@fnsum`, leaf and intrinsic maps, where E214 fires, exemptions), `docs/runtime-m8.md` (M8 bindings, archive names, vendoring CORE-MATH, the port rules; M6's `docs/runtime.md` links to it) | – | `test -s compiler/docs/caps.md && test -s compiler/docs/runtime-m8.md` |
| i20 | test-2 | CREATE `tests/qrows.d/m8.txt` (`Q148 due M8`, `Q158 due M8`, `Q171 due M8`, `Q172 due M8`, `Q144 due M8` (link part), `Q176 due M8`; waivers with reasons if any) | i05–i18 | `make -C compiler qcheck STRICT=1 DUE=M8` |
| i21 | review | run the whole `make -C compiler test`, the runtime sanitizer runs (incl. `test-rt-thread TSAN=1`) and the freestanding suite on a clean tree | i05–i20 | report only |
| i22 | review | spec compliance sweep against `spec/bindings.md` and `spec/modules-and-tooling.md` §5; list differences for the Open questions | i05–i20 | report only |

### Stage M8j: shared/static library emission and C/C++/Rust FFI

Pool size 3. Widths: scaffold 1, code-1 4, code-2 1, test 4, review 1. Runs in parallel with M8i after M8h.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| j00 | scaffold | CREATE `src/driver/hdr_emit.h`, `tests/link/lib/README` | – | `make -C compiler` |
| j01 | code-1 | EDIT `src/lower/emit_fn.c` (M6's; emit `SC_EXPORT` macro guard `#if defined(_WIN32)... #elif defined(__GNUC__)...` and annotate `pub extern "C" fn` and `sc_program_init` definitions) | – | `make -C compiler test` |
| j02 | code-1 | EDIT `src/driver/link_set.c` (M6's; when `--emit-lib` is set, seed reachability from all `pub extern "C" fn` entries in `@cexports` of the root units instead of `main`; error if zero exports) | f02 | `make -C compiler test` |
| j03 | code-1 | EDIT `src/driver/link_run.c` (M6's; handle `--emit-lib=static` via `ar rcs` and `--emit-lib=shared` via `-fPIC -fvisibility=hidden -shared`, selecting `build/rt/pic/libsc_*.a` PIC runtime archives) and `mk/runtime.mk` (PIC archive rule `$(B)/rt/pic/libsc_*.a` with `-fPIC -fvisibility=hidden`) | f02, h05 | `make -C compiler build` |
| j04 | code-1 | CREATE `src/driver/hdr_emit.c` (`hdr_emit_write`: deterministic C99/C++-guarded header emitting C-ABI `struct`/underlying-typed `enum` definitions in dependency order, `pub extern "C" fn` prototypes, and `sc_program_init`) | j00 | `make -C compiler` |
| j05 | code-2 | EDIT `src/driver/cmd_build.c` (M6's; invoke `hdr_emit_write` when `--emit-header=PATH` is passed, after link checks succeed) | j01–j04 | `make -C compiler test` |
| j06 | test | CREATE `tests/unit/test_hdr_emit.c` (header guard, `extern "C"` C++ wrapper, topological struct ordering, C-ABI primitive/pointer/enum mapping, determinism) | j04 | `make -C compiler test-unit ONLY=test_hdr_emit` |
| j07 | test | CREATE `tests/link/lib/ok_shared_c.sh` (build Craft `.so` + `.h` with `--emit-lib=shared --emit-header`; verify `nm -D --defined-only` exports ONLY `pub extern "C" fn` + `sc_program_init` with zero leaked `sc_*` symbols; link & run C host calling `sc_program_init` AND a second C host relying on lazy init) | j05 | `sh compiler/tests/link/lib/ok_shared_c.sh` |
| j08 | test | CREATE `tests/link/lib/ok_static_c.sh` (build Craft `.a` + `.h` with `--emit-lib=static --emit-header`; link into C host with `cc`; run and verify output + binding lazy init) | j05 | `sh compiler/tests/link/lib/ok_static_c.sh` |
| j09 | test | CREATE `tests/link/lib/ok_shared_cxx.sh` (compile a C++ host including the generated `.h` against the Craft `.so` with `c++`/`g++`/`clang++` when present, skip cleanly if no C++ compiler; also test `err_no_exports` when `--emit-lib` has zero `pub extern "C" fn`) | j05 | `sh compiler/tests/link/lib/ok_shared_cxx.sh` |
| j10 | review | read; verify symbol visibility, lazy init without `sc_program_init`, and header C99/C++/`bindgen` compatibility | j06–j09 | report only |

### Totals

| Stage | Tasks | Max width (batch) | Pool |
|---|---|---|---|
| M8a | 12 | 4 | 3 |
| M8b | 39 | 23 | 5 |
| M8c | 27 | 15 | 5 |
| M8d | 15 | 11 | 5 |
| M8e | 15 | 11 | 5 |
| M8f | 9 | 3 | 3 |
| M8g | 20 | 7 | 4 |
| M8h | 15 | 7 | 4 |
| M8i | 20 | 15 | 3 |
| M8j | 11 | 4 | 3 |
| **M8** | **183** | **23** | up to 5 per run |

Parallel width of the milestone: after M8a's scaffold, M8a, M8b and M8c run beside M8f/M8g (about 15 workers if the orchestrator allows several pools); M8d and M8e run side by side. CORE-MATH gap tasks (from `SOURCE.md`) are added to M8d/M8e at run time.

## Open questions

These go to `compiler/docs/spec-issues.md` (an orchestrator action).

1. **E214 and library units.** Decided (R4-5): units in the toolchain `std` directory and compiler-provided units are exempt; every other unit is a program unit.
2. **Capability origin (Q171, Q172).** The spec does not say how a foreign call is attributed to a capability (`fwrite` → `c_stdio`, `exit` → `c_stdlib`, `setjmp` → `c_setjmp`). Implemented: the leaf and intrinsic tables of `capmap.c`.
3. **GC binding C names.** Decided: M6 declares the eight names in `safec_gc.h`; the spec edit of R4-6 records them in `bindings.md` §4.
4. **Thread × GC pairing (§1.6 "rejected at link time").** No code is given. Implemented: E406, a table, and `-u` pins for the weak registration references.
5. **`PATH` bindings.** The spec does not say what PATH is. M6 reads capability macros from `PATH/include/*.h` and links `PATH/*.a`; pairing is not checked for them (R14).
6. **User C flags and E409.** Decided (R4-8): `--cc-flag` and `SAFEC_CFLAGS` are M6's.
7. **Cross compiler for arm32-none.** The preset has no compiler key; `--cc`/`--cc-flag` (M6) carry it.
8. **Vtables and address-taken items (§1.4).** Taking a function's address counts as using it; applied also to vtable construction for `dyn_*` coercions, which the spec does not mention.
9. **Reachability roots.** Decided: roots are `main` (and `test` items in test mode); for `--emit-lib=static|shared` without `main`, exported `pub extern "C" fn` functions in `@cexports` are the roots (Stage M8j, R30).
10. **Stub trap line.** Decided: M6's `sc_trap_stub(family, fn)` with the line `FN: trap: binding not selected: FAMILY`.
11. **Names of the exact math C functions.** `bindings.md` §5.2 names only the transcendentals; `sc_math_` plus the C name is used (`sc_math_round_even`).
12. **"f32 computed in f32" (`math.md`, Accuracy).** Decided by R4-1: CORE-MATH results are correctly rounded, so each call returns the single IEEE `f32` result whatever the internal precision.
13. **Math source and binding name.** Decided (R4-1): CORE-MATH, MIT; binding name `core-math` (key `math = core-math | system`, archive `libsc_math_core.a`). The spec frame amends the "fdlibm/msun" wording (`bindings.md` §5.1, `modules-and-tooling.md` §5, `language.md` Q172 and §0.3, `lib/math.md`).
14. **Zero-valued platform lock.** POSIX does not guarantee `PTHREAD_MUTEX_INITIALIZER` is all zero; true on glibc and musl (tested); `c11` initialises lazily.
15. **Configuration hash.** Decided: M2's `iface_config_hash`; bindings are `TargetCfg` fields.
16. **Program checks 3 and 5.** Decided (R4-4): M7e fills M6's `lchk_proofdeps.c` and `lchk_gate.c`.
17. **"First use" of E214 for GC features.** Implemented per unit (one diagnostic per unit).
18. **`cat`-free examples** (parent M8 pass condition): read as examples that need neither the OS binding nor libc: `spec/examples/print.sc`, `book/examples/ch-12/unsafe_mmio.sc`, and new hook-only programs.
19. **CORE-MATH coverage at the pinned commit.** Functions missing upstream are listed in `SOURCE.md`; each gets an own implementation task (correctly rounded, or with its error bound stated in the report and in `spec-issues.md`).
20. **`@defs` dropped.** M6's `@cexports` lists external C names and `lchk_cnames.c` checks them, so M8 writes no `@defs`; M2's registry list and the index should drop the name.
21. **Deadlines.** Decided (R5-10): lazy; hooks do not fire at expiry; the spec edit records it.
22. **Dynamic unloading (`dlclose`) & multi-`.so` runtime isolation.** With `-fvisibility=hidden`, two independent Craft `.so`s loaded into one host process do not collide on internal `sc_*` symbols, but bindings hold process/library-local state (env snapshot, thread slots, optional Boehm GC) with no `atexit`/teardown hook (`spec/bindings.md` §1.7). M8j guarantees safe single-`.so` and multi-`.so` symbol isolation for non-GC libraries; `dlclose` unloading and shared-runtime `libsafec.so` deduplication are deferred post-M8.
