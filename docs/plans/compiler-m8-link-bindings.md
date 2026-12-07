# PRD: SafeC compiler M8, linking and bindings at scale (link checks, capability summaries, E214, libsafec bindings, freestanding preset)

Status: draft
Workspace: existing (`compiler/` on master; today only `src/base/`, `Makefile`, `tests/unit/`)
Parent: docs/plans/safec-compiler.md (milestone M8; Requirements 22–25 in their M8 part, Requirement 23's link and E409 parts, Requirement 24's arm32-none preset)
Depends on: M2 (`.sci` read/write, `cinclude`, `std/target` constants), M3/M4 (typed HIR, satisfaction records, `types.h`, `reqs.h`), M5 (`sir.h`), M6 (mono, C emitter, driver `compile/build/link`, `Config`, `libsafec` skeleton: `single` thread binding, `posix`/`stdc` OS binding for `sc_os_*`, platform hooks, `mem*`, host presets). Plan files of M1–M7 are written in parallel; every symbol taken from them is listed in "Interfaces / Assumed from MK" and must be reconciled by the orchestrator.
Related: `spec/bindings.md` (all), `spec/modules-and-tooling.md` §5, `spec/language.md` §0.3, §2.4, §4.1, §11.4, §14.4, §15.2 and Annex A rows Q144 Q148 Q158 Q171 Q172 Q176, `spec/rules.md` H.2–H.4, `spec/lib/target.md`, `spec/lib/math.md`, `spec/memory.md` (GC-carrying storage), `spec/generics.md` §1 (Q71, linkage of instantiations)

## Problem

After M6 the compiler turns one unit (or a small closure) into C and links it against a minimal libsafec (single-thread, `posix`/`stdc` OS, hooks, `mem*`). Nothing yet makes **programs of many units** correct and **bindings optional**:

- `spec/modules-and-tooling.md` §5 requires `safec link` to re-check coherence from the interfaces (H.3 link check), to reject duplicate C names, to compute the **linked binding set (selected ∩ used)** from per-function summaries, to generate `sc_program_init` for that set only (Q148), and to refuse fast-math options (E409). M6 has no summaries, so it cannot know what a program uses.
- Q171/Q172 define **E214 at the use**: a call or function value whose summary names a capability that is not selected (family without binding, or target C-library field false). That needs per-function, transitive, generic-aware summaries recorded in every `.sci` (Requirement 22). Without them `--os-binding=none` and `--gc-binding=none` (the default) cannot be enforced, and a freestanding program that imports `std/cli` for its parser cannot be told apart from one that calls `parse_or_exit`.
- `spec/bindings.md` lists C contracts that do not exist yet: the **posix thread binding** (§2.4, about 70 functions, cancellation hooks, rwlock policy, condvar), the **Boehm GC adapter** (§4; names not fixed by the spec), the **`none` stubs** for the five OS families (§1.5), the **bundled math binding** (fdlibm-style; source to be selected, msun rejected) (§5; 23 functions in two precisions, plus the exact operations of §5.2), all built **one function per object file** (§1.6).
- `staleness` and the configuration hash (Q158) must include the C compiler identity, its **predefined-macro-set hash** (which decides how `cinclude` headers translate) and the floating-point flags; the **freestanding preset** (arm32-none) with user trap hooks, no libc and no OS binding has never been built.

The prototype has none of this (no interfaces, no link step, no target configuration; `experiments/prototype/docs/prototype-results.md` has no linking section). Its only relevant artefact is `experiments/prototype/tests/m4/rt.c`, a host runtime for `print.sc`, which becomes the model for freestanding tests with user-supplied C.

## Goal

At the end of M8:

1. `safec build MAIN.sc` over a program of several units (including generic instantiations across units and a wrapper library found through `-I`) re-checks coherence and C-name uniqueness from the interfaces, computes the linked set, generates `sc_program_init` for exactly that set, and links only the archive members the program uses.
2. Every `.sci` carries per-function capability summaries; `safec compile` reports **E214 at the use** for every row of the E214 suite, never at an import, with a fix-it naming the option or target-file field.
3. libsafec ships, under `compiler/runtime/`, the `posix` and `c11` thread bindings, the Boehm GC adapter over the system libgc, the `none` stubs, the fdlibm-style math binding (from the source selected and user-approved in task c00) (plus the exact operations, plus `system` forwarders), each function in its own object file, all tested under ASan/UBSan (TSan for threads).
4. The driver identifies the C compiler, hashes its predefined macros into the configuration, passes `-ffp-contract=off` (GCC/Clang) and refuses fast-math options with E409.
5. The freestanding preset `arm32-none` (and a host-runnable freestanding test preset) builds hook-only examples with **user-defined `sc_platform_trap`/`sc_platform_abort`**, with libsafec's `mem*` and no libc, no OS binding.

## Non-goals

- **No real `posix` implementation of `sc_fs_*`, `sc_proc_*`, `sc_net_*`, `sc_time_*`.** Their C contracts are in `spec/lib/{fs,process,net,time}.md` §9 and belong to the standard-library plan (after M6). M8 only declares them (headers) and provides the `none` stubs, so the link is complete when the family is not selected.
- No Windows or macOS bindings; no wake-object cancellation machinery of the OS binding (§3.4); no `std/*` module sources. Tests use small fixture modules (`tests/link/home/std/*.sc`) that declare the right `extern "C"` names.
- No concurrency lowering (`scope`/`start`/`spawn`/`select`, M9) and no `safec test` (M10). M8 provides the C side and the extension point `sir_stmt_caps()` where M9 reports `CAP_THREAD`.
- No program checks 3 (proof dependencies across units) and 5 (gate level): they read M7's proof records. M8 leaves a hook (`link_check_proofs`, always passing) and lists them in Open questions.
- No new language semantics. Where the spec is silent (see Open questions) the plan states the reading implemented.
- No self-built libgc; no custom `PATH` bindings beyond a documented minimal form (R9).

## Requirements

Each is yes/no checkable. "Suite" means a directory under `compiler/tests/`.

### Summaries and E214 (parent Req 22; Q171, Q172; `spec/bindings.md` §1.4)

1. `compiler/src/caps/caps.h` defines the capability bit set: families `os fs proc net time` (`sc_os_`, `sc_env_`, `sc_sig_`, `sc_stdio_` → `os`; `sc_fs_`; `sc_proc_`; `sc_net_`; `sc_time_`), `gc`, `thread`, and the target capabilities `c_setjmp c_stdio c_stdlib c_time` (`c_mem` gates nothing and has no bit). Unit test: names round-trip, set algebra, `caps_selected(Config)` for each preset.
2. After compiling a unit, its `.sci` holds, for every function the unit emits (extern or `static` generic instance, Q71): the C name, linkage, own capability set, **transitive** (closed) set, and the callee list. A function value (address taken, including vtable construction for `dyn_*`) counts as a call (`spec/bindings.md` §1.4). A generic function's summary is taken at its instantiation, through requirement dispatch (H.4). Test: round trip through read/write, and a recursion cycle (SCC) gives one shared closed set.
3. Capability origin is a **foreign symbol or intrinsic**: references to `extern "C"`/`cinclude` functions are classified by `capmap_symbol` (prefix table for binding families, exact table for libc names: `setjmp longjmp _setjmp` → `c_setjmp`; the `<stdio.h>` output and stream functions → `c_stdio`; `exit abort system` → `c_stdlib`; `clock` → `c_time`), and `GC` also by `gc.*`, `gc(T)` allocation and by `box` of a GC-carrying `T` (`spec/language.md` §11.4). The thread names of `spec/bindings.md` §2.4 give `thread`.
4. **E214 at the use (family).** With `--os-binding=none`, a call or function value in program code whose callee summary contains `os|fs|proc|net|time` is E214 at that expression, naming the item (demangled), the capability and the option (`--os-binding=posix`). The same program that only **imports** the module compiles without diagnostic (Q171). One `err_` test per family, per transitive depth (direct, via helper, via generic instance, via function value).
5. **E214 at the use (target capability).** A summary containing `c_setjmp`, `c_stdio`, `c_stdlib` or `c_time` with the matching target field false is E214 at the use, naming the target-file key; `c_mem` false never produces E214. `HAS_C_*` constants report selection.
6. **E214 for GC features.** With `--gc-binding=none` (default), the first use per unit of `gc(T)`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`, `Dyn`, or a unit with `pragma(dynamic)` is E214 with a fix-it naming `--gc-binding=boehm` (`spec/language.md` §11.4, Q158). A call into a library function whose summary has `gc` is E214 at the call.
7. When both apply (OS binding `none`, item also gated by a missing capability) E214 wins (`spec/bindings.md` §3.6); `HAS_*` stay selection-based and `when (target.HAS_GC)` untaken branches are not checked.
8. No cascades: after E214 is reported at a use, the enclosing function's summary omits that capability, so callers are not reported again.

### Link-time checks and linked set (parent Req 23; `spec/modules-and-tooling.md` §5 "Program checks", `spec/bindings.md` §1.6, §1.7)

9. `safec link`/`build` read all interfaces of the program closure and run, in order: coherence (rules.md H.2 overlap by unification with parameters renamed apart, `where` ignored, lifetimes ignored; determining requirements `Iterator`, `IntoIter`, `Deref`, `DerefMut`, `AsSlice`, `AsSliceMut` by first argument; E506 naming both satisfactions and their units); uniqueness of external C names (two strong definitions of one name: E406; `static` instances never clash, Q71); same prelude laws hash in every unit. A failing check produces no executable and exit status 1/2 per `spec/rules.md` D.2.
10. Link coherence works from `.sci` text alone: a test hand-edits two valid interfaces to hold overlapping satisfactions and expects E506; it never accepts what the per-unit check rejected.
11. **Linked set = selected ∩ used**, computed from the whole-program call graph reachable from `main` (plus `test` items in test mode): `gc` linked iff selected and some reached function has `gc` in its closed set; `thread` linked iff used, or any OS family is used (Q144), choosing the preset's binding, `single` as the fallback; `os` linked iff selected and any family bit is used. Selection alone links nothing: a test builds a program that selects `posix` threads and `boehm` but uses neither and checks (`nm`) that no `sc_mutex_*`, `GC_*` or `sc_os_*` member is in the executable.
12. **`sc_program_init`**: one generated C99 file, byte-identical for equal inputs, defining `void sc_program_init(int argc, char **argv)` that calls, in the fixed order, `sc_gc_init()`, `sc_thread_init()`, `sc_os_init(argc, argv)` for the linked bindings only, with unused parameters cast to `void`; it compiles under `-std=c99 -Wall -Wextra -pedantic -Werror`. Test over all 8 subsets.
13. **`none` stubs.** Every function declared by the family headers (`sc_os_*`/`sc_env_*`/`sc_sig_*`/`sc_stdio_*`, `sc_fs_*`, `sc_proc_*`, `sc_net_*`, `sc_time_*`) has a stub in its own object file in `libsc_os_none.a`; it traps with "binding not selected" and the family name through `sc_platform_trap`+`sc_platform_abort`. The link adds the stub archive for every family whose binding is not selected. A coverage script fails when a declared function has no stub.
14. **Pairing check.** A GC binding and a thread binding that cannot cooperate (thread registration, `spec/bindings.md` §2.4, §4.4) are rejected at link with E406 naming both. Table-driven: `single×boehm`, `posix×boehm`, `c11×boehm` accepted; a thread binding that is a user `PATH` with parallel threads and no registration entry is rejected. When `posix` or `c11` and `boehm` are both linked, the link line pins `sc_gc_thread_register`/`sc_gc_thread_unregister` (`-Wl,-u,...`) so the thread binding's weak references resolve.
15. **E406 from the linker.** The driver parses linker output and turns unresolved symbols into E406: a missing `sc_platform_trap`/`sc_platform_abort`/`sc_platform_entropy` names the hook and says it must be defined on a freestanding target (`spec/bindings.md` §6.4); a missing `sc_thread_abi_1`/`sc_os_abi_1` names the ABI marker (§1.2); other unresolved or duplicate symbols are reported as such. GNU ld and lld formats are covered by fixtures.

### Configuration, C compiler, floating point (Req 22–24; Q158, Q172)

16. The driver probes the C compiler once per build: name, version line, family (`__clang__`, `__GNUC__`, `_MSC_VER`), and a **hash of its predefined-macro set** (sorted `#define` lines, SHA-256) taken under the same flags the compiler will use. The identity and hash enter the configuration hash recorded in each `.sci`; changing the compiler or its macro set (test: a fake `CC` script that alters one macro) makes units stale and **rebuilds** them (not an error); `cinclude` runs its preprocessor with the same flags. The build report prints both sides (SafeC configuration and C compiler macros).
17. **Floating point.** For GCC/Clang the driver passes `-ffp-contract=off`; for MSVC (table data, tested with synthetic identities) `/fp:precise` from `_MSC_VER` 1930, `/fp:strict` below; for an unknown family it passes nothing and the report holds the warning "floating-point contraction not controlled: results may differ from the IEEE semantics of §4.1". The flags are part of the configuration hash.
18. **E409.** Any of `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math`, `/fp:fast` in the command line options for the C compiler, the user's C flags or the target file stops the build with E409 naming the option and `spec/language.md` §4.1. `-fno-fast-math`, `-Os`, `-O2` are not refused. One test per option.
19. Binding selection (`--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding`) is parsed against a binding table (name → archives, libs, include dir, header); defaults come from the preset (`gc=none`, `math=fdlibm`, thread `posix` on Linux presets, `single` fallback, os `none` for freestanding); an unknown name is an error. The `HAS_*` constants for `std/target` (`HAS_GC`, `HAS_THREADS` from `SC_THREAD_PARALLEL`, `HAS_CLOCK`, `HAS_LOCK_FREE_ATOMIC64`, `HAS_ARGS` … `HAS_NET`, `HAS_C_*`) are produced from the `#define SC_…` values of the selected binding headers and the preset's capability keys; all false when the preset is not hosted. Test: each constant for each preset × binding combination.
20. **Presets.** `targets/linux-x86_64.target`, `linux-aarch64.target` and the new `arm32-none.target` all parse under the fixed key set (architecture, OS, endianness, widths, hosted, debug/release, layout sizes and alignments, the four bindings, `c_setjmp c_stdio c_stdlib c_time c_mem`, `math`, `entropy`, `poll_interval_ms`); an unknown key and `poll_interval_ms = 0` are errors. arm32-none has `hosted = false`, `os-binding none`, `thread single`, `gc none`, `math fdlibm`, `c_mem = false`, `c_stdio/c_stdlib/c_time/c_setjmp = false`.

### libsafec bindings (parent Req 25; `spec/bindings.md` §1–§6)

21. **Layout.** Every binding function is one `.c` file, one object (`spec/bindings.md` §1.6). Archives: `libsc_thread_{single,posix,c11}.a`, `libsc_os_{posix,stdc,none}.a`, `libsc_gc_boehm.a`, `libsc_math_{fdlibm,system,exact}.a`, `libsc_platform.a`, `libsc_mem.a` (the last four from M6). A test links a program using exactly one function of each binding and checks with `nm` that only that member and its dependencies are present. Headers include only `<stddef.h>` and `<stdint.h>` and declare names beginning `sc_`/`SC_` (§1.1); a script checks this for every header.
22. **posix thread binding** (`runtime/thread/posix`): the complete surface of §2.4, `sc_thread_abi_1`, capability macros (`SC_THREAD_PARALLEL 1`, `SC_HAS_CLOCK 1`), all-zero storage valid for `sc_mutex_t sc_rwlock_t sc_cond_t sc_scope_t sc_atomicN_t` (§2.2), `SC_*_INIT`, `SC_*_SIZE` ≥ implementation size (compile-time check), status codes (§2.3), writer-preference non-reentrant rwlock with `try_read` giving `SC_BUSY` while a writer waits (§2.4, Q182), condvar bound to its first mutex (misuse traps), both waits cancellation points, `_nc` twins, one-shot cancellation hook semantics and `sc_task_off_cancel` waiting for a running hook (Q144), per-task slot and one destructor, scope body counts as a task, thread registration with the GC binding when linked. Tests pass under `-fsanitize=thread` and under ASan/UBSan.
23. **c11 thread binding** (`runtime/thread/c11`): same surface and tests, via `<threads.h>`; it shares all code with `posix` except the primitive layer (`prim_*`).
24. **GC adapter** (`runtime/gc/boehm`), header `runtime/include/safec_gc.h` with the names fixed in Interfaces (collected zeroed allocation, try variant, traced uncollectable allocation, try variant, traced release, init, thread registration/unregistration), no finalisers, links the **system libgc** (`-lgc`), initialises lazily when `sc_gc_init` was never called, works from threads registered by the thread binding. Tests skip with an explicit message when libgc is absent.
25. **Math binding** (`runtime/math/fdlibm`): every name of `spec/bindings.md` §5.2, `sc_math_NAME` (f64) and `sc_math_NAMEf` (f32) for `sin cos tan asin acos atan atan2 sinh cosh tanh asinh acosh atanh exp exp2 expm1 log log2 log10 log1p pow cbrt hypot`, ported from the source selected in task c00 (user-approved; FreeBSD msun was rejected) with errno, fenv and wrappers removed, no libm symbol referenced (`nm -u` is empty), identical bit results at `-O0`, `-O2`, `-O3` and against a checked-in golden file; accuracy within the table of tolerances against the system libm; special values per `spec/lib/math.md` (Annex F cases for `pow`, `atan2`, `hypot`, `log`, …).
26. **Exact operations** (`runtime/math/exact`): `sc_math_` + `sqrt fabs copysign floor ceil trunc round round_even fmod fmin fmax fma ldexp frexp modf` and their `f` twins, written in plain C99 without libm or fenv, bit-exact (correctly rounded `sqrt`, `fma`, `fmod` exact) against a reference computed with `long double`/integer arithmetic on the test corpus (§5.2 "exact operations are the same under both bindings").
27. **`system` math binding** (`runtime/math/system`): generated one-function forwarders `sc_math_NAME` → `NAME` (compiled with `-fno-builtin`); a test checks they agree bit for bit with libm.
28. The freestanding provisioning (`spec/bindings.md` §6.4, §6.5): with `hosted = false` the driver requires the hooks (a build without `sc_platform_trap` fails with E406 naming it), links `libsc_mem.a` unless `c_mem = true`, and generated C plus the linked libsafec members for the core examples reference no libc symbol (`nm -u` of the final objects, checked in the test).

### Conformance (parent Req 23–25, Conformance)

29. Suites exist and pass in `make -C compiler test`: `tests/link/` (multi-unit `ok_`, E214 `err_`, link `err_`), `tests/bindings/` (runtime scripts), `tests/freestanding/`. Every Annex A row Q148, Q158, Q171, Q172 and the link part of Q144/Q176 has at least one test naming it with a `// q:` tag (waivers in `tests/qrows.d/m8.txt`).
30. `make -C compiler test` is green after every stage; runtime tests run under ASan+UBSan (threads: TSan).

## Design / Approach

### Data flow

```
unit compile (M6 pipeline)                                   program link (this milestone)
  SIR bodies --mono--> instances                               read all .sci of the closure
        |                                                         |
   cgunit/cgbuild: one CgNode per emitted C function               coherence (E506)  cnames (E406)  prelude hash
   own caps by capmap on foreign refs, gc ops, thread ops          |
   edges = direct calls + function values + drops (SIR)            whole-program Cgraph (union of @fnsum, keyed by C name,
        |                                                          statics keyed by unit+name)
   closure: SCC over graph, imported callees read from            reach(main) -> closed caps  -> LinkSet (selected ∩ used)
   SumTab (their .sci)                                              |
        |                                                         proginit.c text, archives in order, -u pins, libs, fp flags
   capuse: E214 at call/fn-value in program units               cc/ld -> parse failures into E406
        |
   .sci gets @fnsum and @defs
```

**Keying.** The graph is keyed by C name because mangling (Q70) is injective. Instances of generics are `static` per unit (generics.md §1, Q71), so their nodes are keyed by unit id plus name; only extern nodes are reachable across units. This gives link reachability from `.sci` alone, with no HIR.

**Summaries as bits.** A capability set is a `uint32_t`. A summary is `closed(f) = own(f) | OR closed(callee)`; SCCs share one value (Tarjan, iterative to avoid deep recursion). Callees in other units are read from the imported interface's `@fnsum`; a callee that is not found (foreign function not classified) contributes nothing.

**Where E214 fires.** The spec (`spec/bindings.md` §1.4) says "at the use in the program being built, at the call or function-value expression, never at the import". It does not say how a *library* unit that itself uses a binding-backed item compiles when the binding is not selected (`std/cli.parse_or_exit` calls `os.args`, yet a freestanding program may import `std/cli`). The reading implemented (Open question 1): the E214 pass runs over **program units** only; units found through the toolchain `std` directory (Q157) and compiler-provided units (Q147) are **exempt**: their summaries are computed and recorded, but no E214 is raised inside them. A use in a program unit of a callee whose closed set contains an unselected capability is E214 at that call; an in-unit callee whose own E214 has already been reported contributes the reduced set (R8). Generic bodies are scanned once as written (concrete callees) and again per instance for dispatched edges; the diagnostic position is the instantiating call when the capability arrives through dispatch.

**GC features** are language-level and are checked on HIR types and calls (`gcuse.c`), independent of summaries, plus the `gc` bit for library functions.

**Link set.** `used = closed(root)` where root is `main` (all `test` items in test mode). `thread_linked = used.thread or used has any family` (Q144), name from the preset, `single` last. `gc_linked = selected && used.gc`. `os_linked = selected && any family used`. Families that are not selected get their `none` stub archive always, because library objects name the functions even when no user path reaches them (§1.5); the archive pulls only referenced members. Extra link-line material comes from a binding table (`bindtab.c`): archives in order (thread, gc, os, math, platform, mem), `-lpthread`/`-lgc`/`-lm` as the binding needs, and `-u` pins for thread×GC registration.

**Pairing mechanism.** The thread binding calls `sc_gc_thread_register`/`unregister` through weak references (`__attribute__((weak))`), valid with GCC and Clang. Weak references do not pull archive members, so the link pins both symbols when `gc` and a parallel thread binding are linked. The generated `sc_program_init` stays exactly the three calls of §1.7.

### Runtime layout

```
runtime/
  (build: libsafec core is M6r1's mk/runtime.mk; M8 adds compiler/mk/rt_*.mk fragments only;
   mk/rt_common.mk defines the archive/test templates)
  include/                   safec_gc.h safec_none.h safec_math.h safec_os_{fs,proc,net,time}.h
                             (safec_gc.h, safec_math.h, safec_thread.h, safec_os.h, safec_platform.h: created by M6;
                              safec_thread.h completed as ABI-1 by M9.0; M8 edits only)
  thread/common/             tcb.h impl.h prim.h + one function per file  (shared by posix and c11)
  thread/posix/ thread/c11/  prim_types.h safec_thread_conf.h prim_{posix,c11}.c
  gc/boehm/                  one function per file
  os/none/                   none_trap.c; stubs generated from the headers by tools/genstub
  math/fdlibm/ math/exact/ math/system/ math/upstream/ (vendored selected source, licence, provenance)
  tools/genstub.c
```

Build modes: `build/rt/` (release flags, what the driver links), `build/rt-san/` (ASan+UBSan, tests), `build/rt-tsan/` (TSan, thread tests). Flags: `-std=c99` for everything except the thread bindings and the GC adapter (`-std=c11 -D_POSIX_C_SOURCE=200809L`), `-Wall -Wextra -Wpedantic -Werror`, math additionally `-O2 -ffp-contract=off -fno-builtin`.

**Thread binding layering.** Everything except the primitive layer is written once: `prim.h` declares thread start/join, mutex, condition variable (with a deadline), monotonic clock and one TLS slot, implemented by `prim_posix.c` (`pthread_*`, `pthread_cond_clockwait` on `CLOCK_MONOTONIC`) and `prim_c11.c` (`mtx_*`, `cnd_*`, `tss_*`, `thrd_*`; `mtx_t`/`cnd_t` need explicit init, so the prim layer lazily initialises behind a state word to honour "all-zero is valid"). The user-visible `sc_mutex_t`, `sc_rwlock_t`, `sc_cond_t` are implemented as a lock word + prim mutex + prim cond so that **every blocking wait is one function** (`tcb_wait`) that registers the waited object in the task's control block; `tcb_cancel` sets the flag, calls the hook once and wakes that object. Cancellation, deadlines, `_nc` forms and `single`-like deadlock traps all follow from it. Common code is compiled once per binding directory tree.

**Atomics** are templated by width: `atomic_load.c` etc. are compiled four times with `-DSC_W=8|16|32|64` by static pattern rules in `thread.mk`; implementation via `__atomic_*` builtins (GCC, Clang); `is_lock_free` via `__atomic_always_lock_free`.

**GC adapter.** Fixed names in Interfaces; `sc_gc_alloc` traps on exhaustion (`sc_platform_trap` message "out of memory", then `sc_platform_abort`), `sc_gc_try_alloc` returns NULL (libgc's default `GC_oom_fn` returns NULL); the traced pair is `GC_MALLOC_UNCOLLECTABLE`/`GC_FREE`; registration uses `GC_register_my_thread` with `GC_get_stack_base`, requiring `GC_allow_register_threads()` in `sc_gc_init`.

**`none` stubs** are generated, not hand written: `tools/genstub` reads the family headers (one prototype per line, `/* family */` free; family inferred from the name prefix), emits one `.c` per function that copies the prototype and traps through `sc_none_trap(family, name)`, and `names.txt` for the coverage test. Headers are hand-extracted once from the spec tables and are the single source of truth.

**Math port rules.** The source is NOT fixed yet: FreeBSD msun was rejected by the user (licence). Task c00 compares candidates (musl libm, MIT; CORE-MATH, MIT, correctly rounded; an own implementation from published algorithms) against the criteria: licence acceptable to the user, coverage of every f64/f32 name of `spec/lib/math.md`, accuracy (and whether f32 computes in f32), size; it records the recommendation in `runtime/math/SOURCE.md`, and **vendoring (c03) starts only after the user approves it** (gate). The selected source is vendored into `runtime/math/upstream/` with licence and provenance by a script; ported files live in `runtime/math/fdlibm/` and differ only by: renaming to `sc_math_*` (internal kernels `sc_fd_*`), replacing the source's private header (e.g. `math_private.h`/`libm.h`) by `fdlibm_priv.h` (word access via unions, no `__weak_reference`, no `long double`, no fenv, no errno wrappers), one public function per file. The reproducibility argument is `spec/language.md` §4.1 plus the driver flags. Exact operations are separate code (§5.2).

**Freestanding testing without a cross toolchain.** CI hosts have no `arm-none-eabi-gcc`. Three layers: (1) the `arm32-none` preset is parsed and its configuration drives generation; the generated C is syntax-checked with `cc -m32 -malign-double -ffreestanding -std=c99 -fsyntax-only` (x86-32 with `-malign-double` matches the AAPCS layout the preset declares; skipped with a message when `-m32` headers are missing) or `arm-none-eabi-gcc` when present; (2) a host-runnable freestanding preset `tests/freestanding/host-fs.target` (x86_64, `hosted=false`, no bindings, `c_mem=false`) is built `-ffreestanding -nostdlib -static` with a test C file defining `_start` (raw syscalls), `print_i32`, `sc_platform_trap` and `sc_platform_abort`, so examples really run; (3) link failures are tested by omitting hooks.

### Parallel structure

Eight stages; runtime stages never touch compiler code and compiler stages never touch the runtime except through headers fixed in `[scaffold]`. Within a stage almost every function is its own task because headers carry all declarations. `Makefile` edits are confined to scaffold tasks; each area owns a `runtime/mk/*.mk` fragment (included with a wildcard), so concurrently running stages do not collide on a shared file.

## Interfaces

### Headers owned by M8 (key declarations)

**`compiler/runtime/include/safec_gc.h`** (CREATED BY M6 with exactly these names, which M6's lowering of `gc.*`/`box` of GC-carrying types and the generated `sc_program_init` use; M8 implements them in `gc/boehm/` and only EDITs the header to add comments or attributes; `spec/bindings.md` §4 leaves the names open, Open question 3):
```c
void  sc_gc_init(void);                       /* GC_INIT(); lazy on first use too */
void *sc_gc_alloc(size_t n);                  /* collected, zeroed; traps when exhausted */
void *sc_gc_try_alloc(size_t n);              /* NULL when exhausted */
void *sc_gc_alloc_traced(size_t n);           /* scanned, never collected, zeroed; traps */
void *sc_gc_try_alloc_traced(size_t n);       /* NULL when exhausted */
void  sc_gc_free_traced(void *p);             /* matching release */
void  sc_gc_thread_register(void);            /* calling thread; idempotent */
void  sc_gc_thread_unregister(void);
```
**`safec_none.h`**: `void sc_none_trap(const char *family, const char *fn) SC_NORETURN;`.
**`safec_math.h`** (declared by M6; M8 implements every name and may only add missing declarations): `double sc_math_NAME(double …)`/`float sc_math_NAMEf(float …)` for the 23 names of §5.2 (`atan2`, `pow`, `hypot` take two arguments), and for the exact set `sqrt fabs copysign floor ceil trunc round round_even fmod fmin fmax fma ldexp(double,int) frexp(double,int*) modf(double,double*)` plus `f` twins; includes only `<stddef.h>` and `<stdint.h>`.
**`safec_os_{fs,proc,net,time}.h`**: the prototypes of `spec/lib/fs.md` §9 (28 functions), `process.md` §9 (10), `net.md` §9 (16), `time.md` §9 (4), plus the types they need (`sc_stat`, `sc_dir_t`, `sc_child_t`, `sc_sigset_t` if not in `safec_os.h`), one prototype per line.
**`runtime/thread/common/tcb.h`** (internal):
```c
typedef struct sc_tcb sc_tcb;
struct sc_tcb { prim_mu mu; prim_cv cv; uint32_t cancelled; uint64_t deadline_ms; /* 0 = none */
  struct sc_tcb *parent; void (*hook)(void *); void *hook_arg; uint32_t hook_state; /* 0 none 1 armed 2 running 3 done */
  void *slot; prim_cv *wait_cv; prim_mu *wait_mu; };
sc_tcb *tcb_self(void);                      /* creates the main task's tcb lazily */
int     tcb_cancelled(const sc_tcb *);       /* flag set or effective deadline passed */
int64_t tcb_budget_ms(const sc_tcb *);       /* -1 none, 0 passed */
void    tcb_cancel(sc_tcb *);                /* set flag, run hook once, wake the waited object */
int     tcb_wait(sc_tcb *, prim_cv *, prim_mu *held, int64_t timeout_ms, int cancellable);
                                              /* SC_OK woken, SC_CANCELLED, SC_TIMEOUT */
```
**`thread/common/prim.h`**: `prim_thread_start(prim_thread*, void(*)(void*), void*)`, `prim_thread_join`, `prim_mu_{lock,trylock,unlock,destroy}`, `prim_cv_{wait,timedwait,signal,broadcast,destroy}` (`timedwait(cv, mu, abs_ms)`: 0 woken, 1 timeout), `uint64_t prim_now_ms(void)`, `prim_tls_get/set`.
**`thread/*/safec_thread_conf.h`**: `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64`, `SC_{SCOPE,TASK,MUTEX,RWLOCK,COND}_SIZE`, `SC_ATOMIC{8,16,32,64}_SIZE`.

**`compiler/src/caps/caps.h`** (new directory, owned by M8):
```c
typedef uint32_t CapSet;
enum { CAP_OS=1u<<0, CAP_FS=1u<<1, CAP_PROC=1u<<2, CAP_NET=1u<<3, CAP_TIME=1u<<4,
       CAP_GC=1u<<5, CAP_THREAD=1u<<6,
       CAP_C_SETJMP=1u<<8, CAP_C_STDIO=1u<<9, CAP_C_STDLIB=1u<<10, CAP_C_TIME=1u<<11 };
#define CAP_FAMILIES (CAP_OS|CAP_FS|CAP_PROC|CAP_NET|CAP_TIME)
#define CAP_TARGET_C (CAP_C_SETJMP|CAP_C_STDIO|CAP_C_STDLIB|CAP_C_TIME)
const char *cap_name(CapSet one);                        /* "os" "fs" ... "c_setjmp" */
CapSet      cap_parse(const char *s, size_t n);          /* 0 if unknown */
size_t      cap_list(CapSet s, const char **out, size_t max);
CapSet      caps_selected(const Config *cfg);            /* families iff os!=none, gc iff gc!=none, thread always, c_* from fields */
CapSet      capmap_symbol(const char *csym);             /* foreign C name -> caps */
CapSet      capmap_intrinsic(const char *unit, const char *name);
CapSet      sir_stmt_caps(const SirStmt *s, const SirTerm *t);  /* extension point; M9 adds scope/spawn/select */
int         capmsg_e214(Diags *d, Pos at, const char *item, CapSet missing, const Config *cfg); /* text + fix-it */
bool        unit_exempt(const Unit *u);                  /* std dir or compiler-provided (Open question 1) */
int         caps_unit_check(CapCtx *cx);                 /* E214 over program units; fills closed sets */
int         gcuse_check(Hir *h, const Config *cfg, Diags *d);
```
**`compiler/src/link/cgraph.h`** (owned by M8; file layout of the `.sci` sections below):
```c
enum { CG_EXTERN, CG_STATIC };
typedef struct { Sym unit, cname; uint8_t linkage; CapSet own, closed; uint32_t first, n; } CgNode;
typedef struct Cgraph Cgraph;
typedef struct SumTab SumTab;                            /* cname -> FnSum over loaded interfaces */
typedef struct { Sym cname; CapSet closed; } FnSum;
Cgraph  *cg_new(Arena *a);
uint32_t cg_node(Cgraph *g, Sym unit, Sym cname, int linkage);
void     cg_own(Cgraph *g, uint32_t n, CapSet c);
void     cg_edge(Cgraph *g, uint32_t from, uint32_t to);
uint32_t cg_edge_ext(Cgraph *g, uint32_t from, Sym cname);   /* callee in another unit */
void     cg_close(Cgraph *g, const SumTab *imported);        /* fills .closed, SCC aware */
const FnSum *sumtab_get(const SumTab *t, Sym cname);
int      sci_fnsum_write(FILE *out, const Cgraph *g, const Interner *in);
int      sci_fnsum_read(const char *text, size_t len, Cgraph *g, Interner *in, Diags *d);
```
**`.sci` sections** (text, one line per record; documented in `compiler/docs/interface-format.md`):
```
@fnsum
fn <cname> ext|stat own=<caps,csv|-> closed=<caps,csv|-> -> <cname> <cname> ...
@defs
def <cname> strong|inst
@config            (extends M6's record)
cc.name=gcc cc.version=... cc.family=gcc cc.macros=<sha256> fp.flags=-ffp-contract=off math=fdlibm caps=... hash=<sha256 over the canonical, key-sorted text>
```
**`compiler/src/link/link.h`**:
```c
typedef struct { bool gc, thread, os; const char *thread_name, *os_name, *gc_name; CapSet stubs; } LinkSet;
typedef struct { const Config *cfg; Interface **units; size_t nunits; Sym main_cname; bool test_mode; } LinkIn;
typedef struct { char **objs, **archives, **libs, **pins, **cflags; char *init_c; /* text of sc_program_init */ } LinkPlan;
LinkSet linkset_compute(const Cgraph *whole, Sym root, const Config *cfg, Diags *d);
int     pairs_check(const LinkSet *ls, Diags *d);                       /* E406 on incompatible thread x gc */
char   *proginit_emit(const LinkSet *ls);                               /* C99 text */
int     link_check_coherence(Interface **u, size_t n, Diags *d);        /* E506 */
int     link_check_cnames(Interface **u, size_t n, Diags *d);           /* E406 */
int     link_check_prelude(Interface **u, size_t n, Diags *d);
int     link_check_proofs(Interface **u, size_t n, Diags *d);           /* hook for M7: returns 0 */
int     link_plan(const LinkIn *in, LinkPlan *out, Diags *d);           /* runs all checks, computes set, builds the plan */
void    link_report(FILE *out, const LinkIn *in, const LinkSet *ls);    /* the build report */
```
**Driver headers** (new files in `src/driver/`, M6's directory):
```c
/* ccid.h */  typedef enum { CCF_UNKNOWN, CCF_GCC, CCF_CLANG, CCF_MSVC } CcFamily;
  typedef struct { char *name, *version; CcFamily family; int msc_ver; char macro_hash[65]; } CcId;
  int  ccid_probe(const char *cc, const char *const *flags, size_t nflags, CcId *out, Diags *d);
  void ccid_hash_macros(const char *dump, size_t n, char out[65]);   /* sorted lines, SHA-256 hex */
/* fpflags.h */ typedef struct { const char *flags[4]; size_t n; const char *warning; } FpPlan;
  FpPlan fp_plan(const CcId *cc);
  const char *fp_refused(const char *opt);                           /* the refused option's name or NULL */
  int  fp_scan(const char *const *argv, size_t n, const char **bad); /* E409 helper */
/* ldmsg.h */   enum { LD_UNDEF, LD_DUP }; typedef struct { int kind; char sym[256]; } LdIssue;
  size_t ld_parse(const char *text, LdIssue *out, size_t max);       /* GNU ld, lld */
  const char *ld_hook_name(const char *sym);                         /* "sc_platform_trap", "sc_thread_abi_1", ... or NULL */
/* bindtab.h */ typedef enum { BK_GC, BK_THREAD, BK_OS, BK_MATH } BindKind;
  typedef struct { BindKind kind; const char *name, *archive, *libs, *incdir, *header; } BindDesc;
  const BindDesc *bind_find(BindKind k, const char *name);
  int  bind_macros(const BindDesc *b, const char *rtroot, CapMacros *out);  /* reads #define SC_... 0|1 */
  int  bind_select(const Target *t, const char *const *opts, size_t n, BindSel *out, Diags *d);
```

### Assumed from MK

- **From M0:** `base/hash.h` (`sha256_hex`), `base/vec.h`, `base/map.h`, `base/strbuf.h`, `diag_note`/`diag_fix` (M0b); `tests/run.sh` with M0's directive set and modes; waivers in `tests/qrows.d/m8.txt` (rows are named by `// q:` tags); the `mk/<area>.mk` convention (M8 never edits the Makefile); driver tables in M0c's `options.c` (flag rows) and `pipeline.c` (Stage rows); `tests/unit/harness.h`.
- **From M2:** `sema/interface.h`: `iface_load`, `iface_write`, `iface_register_kind` with unknown-section preservation, `iface_config_hash` (the one configuration-hash implementation; M8 adds its keys to the hashed config, it does not hash itself); `TargetCfg` in `sema/tcfg.h` (M8f EDITs it to add the binding fields), `tcfg_set`; `unit_is_compiler_provided`, `unit_in_std_dir` (Q157); `HirUnit.dynamic`; `std/target` constants from the config; `cinclude` taking its preprocessor command from `ccid`; `$SAFEC_HOME` and `compiler/std/` search (provided by M2).
- **From M3/M4:** typed HIR (M2's `HirExpr` `HX_*` kinds, `HirItem` = `HirDef`) with call and function-value nodes carrying `Pos` and the resolved callee; `types.h`: `TyCtx`, `const Type*`, `ty_subst`, `Type.shape` equality (region-erased) instead of a `type_unify`; `traits.h`: `ty_is_gc_carrying(TyCtx*, const Type*)`; `reqs.h` (M4 name map): `@sats` written by M4's `iface_sats.c` through `iface_register_kind`, `sat_overlap`, determining = `req_get(id)->flags & RQ_DETERMINING`, dispatch = `req_resolve`, `coh_check_all` for the link-time coherence re-check.
- **From M5:** `sir.h`: `SirBody`, its blocks, `ST_*` statements, `SirTerm` call and drop terminators (callee kinds: direct function, function value, indirect), `SirRvalue` `RV_*` function constants, `SirTy`; per-statement `Pos` and HIR origin.
- **From M6:** `lower/mono.h` (`Inst` iterator: C name, linkage, monomorphic `SirBody*`), `mangle.h` (`mangle_display`); `driver/sumry.h`: THE `Summary` record and the `@fnsum` writer/reader (M8g adds capability bits through its API and never redefines `Summary`); driver files `target.h`, `ccdrv.h`, `cmd_build.c`, `cmd_link.c` (M8 edits them in single dedicated tasks); `runtime/`: `mk/runtime.mk` (libsafec build), `include/safec_gc.h` and `safec_math.h` (declarations M8 implements), `include/safec_thread.h` (completed by M9.0) including `safec_thread_conf.h`, `include/safec_os.h` (`sc_handle_t`), `include/safec_platform.h`, `platform/`, `libsc_mem.a`, `os/posix/`, `os/stdc/`; `targets/linux-*.target`. Until M8f merges, M6's `ccinv.c` reads `SAFEC_CFLAGS` provisionally; M8f defines `--cc-flag` and `$SAFEC_CFLAGS` for good.
- **From M9.0 (contracts, runs early):** the ABI-1 `runtime/include/safec_thread.h` and the per-binding `safec_thread_conf.h` contract; M8b builds `posix` and `c11` against it (decision D2). M9 keeps `single` and the task/scope runtime.
- **From M7:** nothing required; checks 3 and 5 (proof dependencies, gate) plug into `link_check_proofs`.
- **From M9 (later):** fills `sir_stmt_caps` for `scope`, `start`, `spawn`, `select`, `sleep`, `checkpoint`.

M8b starts only after M9.0 is merged (the ABI-1 header is its contract); task b03 audits the header against `spec/bindings.md` and edits only what M9.0 left open. If `safec_os.h` lacks `sc_handle_t` or the sized storage types, task a13 adds them.

## Execution plan

### Stages and order

| Stage | Content | Needs | Can run with |
|---|---|---|---|
| M8a | `mk/rt_*.mk` fragments, GC adapter, family headers, `none` stubs | M6r1 (`mk/runtime.mk`, headers) | **its `[scaffold]` batch first** (it creates `mk/rt_common.mk`), then everything below |
| M8b | thread bindings `posix` + `c11` | M8a scaffold, M9.0 merged (ABI-1 `safec_thread.h`) | M8c, M8f, M8g |
| M8c | math: source selection (user gate), vendoring, `system` forwarders, f64 | M8a scaffold; c03 only after the user approves c00 | M8b, M8f, M8g |
| M8d | math: fdlibm f32 | M8c merged | M8e, M8h |
| M8e | math: exact operations | M8c merged | M8d, M8h |
| M8f | driver: C compiler identity + macro hash, FP flags, E409, ld parsing, binding table, presets | M6 driver, M2 interface | M8b, M8c, M8g |
| M8g | `caps/` + program graph: capability bits on M6's summaries, `@defs`, E214 | M2, M3/M4, M5, M6 mono and `sumry.h` | M8b, M8c, M8f |
| M8h | `link/`: linked set, proginit, coherence, C names, pairing, plan, report, driver integration | M8g, M8f (code); M8a–M8e (end-to-end tests only) | M8d, M8e |
| M8i | freestanding preset, E214 suite, multi-unit conformance, docs, Q rows | M8h and all runtime stages | – |

Order: M8a-scaffold, then {M8a rest, M8b, M8c, M8f, M8g} in parallel, then {M8d, M8e, M8h} in parallel, then M8i.

**Critical path (one line):** M8g scaffold → M8g code-1/code-2 (caps, cgbuild, capuse) → M8g test → M8h scaffold → M8h code-1 (linkset/proginit/coherence) → M8h code-2 (driver wiring) → M8h test → M8i scaffold → M8i tests → review; the runtime stages (M8a–M8e) are off the critical path and only gate M8h/M8i end-to-end tests.

Conventions for every table: `done when` is a command run from the repo root; `make -C compiler test` must be green at each stage end. Workers add no Makefile lines outside `[scaffold]`. A mechanical vendoring task (fdlibm ports) may exceed 150 lines because it is copy plus rename; the cap is about reasoning, not bytes. `[review]` tasks read the merged stage and report; fixes are added at run time.

Paths below are relative to `compiler/` unless they start with `docs/` or `spec/`.

### Stage M8a: runtime skeleton, GC adapter, family headers, none stubs

Pool size 4. Widths: scaffold 3, code-1 9, code-2 3, test 4, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE `mk/rt_common.mk` (no Makefile edit; appends `rt-test` to `TEST_TARGETS`). common.mk: build modes `rt` `rt-san` `rt-tsan`, one-object-per-`.c` archive template `RT_ARCHIVE(name,dir,flags)`, test template for `tests/runtime/test_*.c`, `include mk/*.mk` | – | `make -C compiler` |
| a02 | scaffold | EDIT `runtime/include/safec_gc.h` (M6's; check the eight names, add comments/attributes only); CREATE `runtime/include/safec_none.h` (declarations of Interfaces) | – | `cc -std=c99 -pedantic -Wall -Wextra -Werror -fsyntax-only -x c compiler/runtime/include/safec_gc.h` |
| a03 | scaffold | CREATE `tests/runtime/rt.h` (harness include, `RT_SKIP(msg)`), `tests/runtime/support/hooks.c` (defines `sc_platform_trap`/`sc_platform_abort` recording the message and `longjmp`ing to a test checkpoint) | – | `make -C compiler` |
| a04 | code-1 | CREATE `runtime/tools/genstub.c` (prototype lines → one stub `.c` each + `names.txt`; family from prefix table `sc_os_ sc_env_ sc_sig_ sc_stdio_`→os, `sc_fs_`, `sc_proc_`, `sc_net_`, `sc_time_`; handles function-pointer parameters, `void` and pointer returns) | a02 | `make -C compiler build/tools/genstub` |
| a05 | code-1 | CREATE `runtime/os/none/none_trap.c` (`sc_none_trap`: composes `none-stub: trap: explicit: binding not selected: FAMILY (FN)\n`, `sc_platform_trap`, `sc_platform_abort`) | a02 | `make -C compiler` |
| a06 | code-1 | CREATE `runtime/include/safec_os_fs.h` from `spec/lib/fs.md` §9 | – | `cc -std=c99 -pedantic -Wall -Wextra -Werror -fsyntax-only -x c compiler/runtime/include/safec_os_fs.h` |
| a07 | code-1 | CREATE `runtime/include/safec_os_proc.h` from `spec/lib/process.md` §9 | – | same command on this header |
| a08 | code-1 | CREATE `runtime/include/safec_os_net.h` from `spec/lib/net.md` §9 | – | same command on this header |
| a09 | code-1 | CREATE `runtime/include/safec_os_time.h` from `spec/lib/time.md` §9 | – | same command on this header |
| a10 | code-1 | CREATE `runtime/gc/boehm/gc_init.c`, `gc_thread_register.c`, `gc_thread_unregister.c` | a02 | `make -C compiler build/rt/gc/boehm/gc_init.o` |
| a11 | code-1 | CREATE `runtime/gc/boehm/gc_alloc.c`, `gc_try_alloc.c` | a02 | `make -C compiler build/rt/gc/boehm/gc_alloc.o` |
| a12 | code-1 | CREATE `runtime/gc/boehm/gc_alloc_traced.c`, `gc_try_alloc_traced.c`, `gc_free_traced.c` | a02 | `make -C compiler build/rt/gc/boehm/gc_free_traced.o` |
| a13 | code-2 | EDIT `runtime/include/safec_os.h` (include the four family headers at the end; add `sc_handle_t`, `sc_stat`, `sc_dir_t`, `sc_child_t`, `sc_sigset_t` if M6 did not) | a06–a09 | `cc -std=c99 -pedantic -Wall -Wextra -Werror -fsyntax-only -x c compiler/runtime/include/safec_os.h` |
| a14 | code-2 | CREATE `mk/rt_gc.mk` (probe `gc.h`+`-lgc`; archive `libsc_gc_boehm.a` for rt/rt-san; when absent the target prints "libgc not found, skipped" and tests skip) | a10–a12 | `make -C compiler build/rt/libsc_gc_boehm.a` (or the skip line) |
| a15 | code-2 | CREATE `mk/rt_none.mk` (build genstub, generate stubs from `include/safec_os*.h` into `build/gen/none/`, archive `libsc_os_none.a`, `names.txt`) | a04, a05, a13 | `make -C compiler build/rt/libsc_os_none.a` |
| a16 | test | CREATE `tests/runtime/test_genstub.c`, `tests/runtime/fixtures/stubs_in.h` (function pointer parameter, void/pointer/`size_t` returns, `const` pointers) | a04 | `make -C compiler test-genstub` |
| a17 | test | CREATE `tests/runtime/check_cover.sh` (every prototype name in the family headers and `safec_os.h` has an object in `libsc_os_none.a`), `tests/runtime/test_none_calls.c` (one stub per family: trap message names the family, via `support/hooks.c`) | a15 | `make -C compiler test-none` |
| a18 | test | CREATE `tests/runtime/test_gc_boehm.c` (alloc zeroed, uncollectable survives `GC_gcollect`, collected garbage freed with a finalisation-free probe via `GC_get_heap_size`, registration from a raw pthread, try variants, skip if no libgc) | a14 | `make -C compiler test-gc` |
| a19 | test | CREATE `tests/runtime/check_headers.sh` (every `runtime/include/*.h` and `thread/*/safec_thread_conf.h`: includes only `<stddef.h>`/`<stdint.h>`, compiles alone under `-std=c99 -pedantic -ffreestanding`, every declared identifier starts `sc_`/`SC_`) | a06–a09, a13 | `make -C compiler check-headers` |
| a20 | review | read the stage; check names against `spec/bindings.md` §1.1, §1.5, §4 | a14–a19 | report only |

### Stage M8b: posix and c11 thread bindings

Pool size 5. Widths: scaffold 5, code-1 23, test 9, review 2. Conflicts: none, every code task owns distinct files.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE `runtime/thread/common/tcb.h`, `impl.h` (`sc_mutex_impl`, `sc_rwlock_impl`, `sc_cond_impl`, `sc_scope_impl`, `sc_task_impl`; all-zero valid), `prim.h` (declarations of Interfaces) | a01 | `cc -std=c11 -fsyntax-only` on each with `-Iruntime/thread/posix` |
| b02 | scaffold | CREATE `runtime/thread/posix/prim_types.h`, `posix/safec_thread_conf.h`, `c11/prim_types.h`, `c11/safec_thread_conf.h` (sizes generous, checked in b28) | b01 | `make -C compiler check-headers` |
| b03 | scaffold | EDIT `runtime/include/safec_thread.h` (M9.0's ABI-1; audit only, against `spec/bindings.md` §2.2–§2.4: select arm struct, `SC_SELECT_*`, condvar, fence, hooks, `SC_*_INIT`; include `safec_thread_conf.h`) | – | `cc -std=c99 -pedantic -Wall -Wextra -Werror -fsyntax-only -Iruntime/thread/posix -x c runtime/include/safec_thread.h` |
| b04 | scaffold | CREATE `mk/rt_thread.mk` (archives `libsc_thread_posix.a`, `libsc_thread_c11.a`: common tree compiled once per binding, atomics by static pattern rule with `-DSC_W=8/16/32/64`, tests run for both bindings, TSan variant `test-thread-tsan`) | b01, b02 | `make -C compiler build/rt/libsc_thread_posix.a` (empty archive allowed until code lands) |
| b05 | scaffold | CREATE `tests/runtime/threadrt.h` (raw thread spawn helper, barrier, event, deadline helper) | a03 | `make -C compiler` |
| b06 | code-1 | CREATE `thread/common/tcb.c` (`tcb_self`, `tcb_cancelled`, `tcb_budget_ms`, `tcb_cancel`) | b01 | `make -C compiler build/rt/thread/posix/tcb.o` |
| b07 | code-1 | CREATE `thread/common/blocking.c` (`tcb_wait`) | b01 | `make … build/rt/thread/posix/blocking.o` |
| b08 | code-1 | CREATE `thread/common/init.c` (`sc_thread_init`: main tcb, weak GC registration), `thread/common/abi.c` (`const int sc_thread_abi_1 = 1;`) | b01 | `make … init.o` |
| b09 | code-1 | CREATE `thread/common/scope_enter.c` | b01 | `make … scope_enter.o` |
| b10 | code-1 | CREATE `thread/common/scope_cancel.c` (fires hooks of tasks in the scope and nested scopes) | b01 | `make … scope_cancel.o` |
| b11 | code-1 | CREATE `thread/common/scope_exit.c` (joins every child, never cancellable) | b01 | `make … scope_exit.o` |
| b12 | code-1 | CREATE `thread/common/task_start.c` (thread entry wrapper: GC registration, slot destructor, completion signal; `SC_NOMEM` on failure) | b01 | `make … task_start.o` |
| b13 | code-1 | CREATE `thread/common/task_join.c`, `task_cancel.c` | b01 | `make … task_join.o` |
| b14 | code-1 | CREATE `thread/common/checkpoint.c`, `sleep_ms.c` | b01 | `make … sleep_ms.o` |
| b15 | code-1 | CREATE `thread/common/mutex_lock.c`, `mutex_lock_nc.c`, `mutex_trylock.c`, `mutex_unlock.c`, `mutex_destroy.c` | b01 | `make … mutex_lock.o` |
| b16 | code-1 | CREATE `thread/common/rwlock_read.c`, `rwlock_read_nc.c`, `rwlock_try_read.c`, `rwlock_read_unlock.c` (writer preference, non-reentrant) | b01 | `make … rwlock_read.o` |
| b17 | code-1 | CREATE `thread/common/rwlock_write.c`, `rwlock_write_nc.c`, `rwlock_try_write.c`, `rwlock_write_unlock.c`, `rwlock_destroy.c` | b01 | `make … rwlock_write.o` |
| b18 | code-1 | CREATE `thread/common/cond_wait.c`, `cond_wait_timeout.c`, `cond_notify_one.c`, `cond_notify_all.c`, `cond_destroy.c` (mutex binding, misuse trap) | b01 | `make … cond_wait.o` |
| b19 | code-1 | CREATE `thread/common/atomic_fence.c`, `atomic_load.c`, `atomic_store.c`, `atomic_swap.c` (templates over `SC_W`) | b01, b04 | `make … atomic_load8.o` |
| b20 | code-1 | CREATE `thread/common/atomic_cas.c`, `atomic_is_lock_free.c` | b01, b04 | `make … atomic_cas64.o` |
| b21 | code-1 | CREATE `thread/common/atomic_fetch_add.c`, `_sub.c`, `_and.c`, `_or.c`, `_xor.c` | b01, b04 | `make … atomic_fetch_xor16.o` |
| b22 | code-1 | CREATE `thread/common/chan_new.c`, `chan_free.c`, `chan_close.c`, `chan_send.c` | b01 | `make … chan_send.o` |
| b23 | code-1 | CREATE `thread/common/chan_recv.c`, `chan_try_recv.c` | b01 | `make … chan_recv.o` |
| b24 | code-1 | CREATE `thread/common/select.c` (`sc_select`, `SC_SELECT_*`) | b01 | `make … select.o` |
| b25 | code-1 | CREATE `thread/common/task_cancelled.c`, `task_budget_ms.c`, `task_on_cancel.c`, `task_off_cancel.c`, `task_slot.c`, `task_slot_dtor.c` | b01 | `make … task_on_cancel.o` |
| b26 | code-1 | CREATE `thread/posix/prim_posix.c` | b01, b02 | `make … build/rt/thread/posix/prim_posix.o` |
| b27 | code-1 | CREATE `thread/c11/prim_c11.c` (lazy init behind a state word) | b01, b02 | `make … build/rt/thread/c11/prim_c11.o` |
| b28 | code-1 | CREATE `thread/common/size_chk.c` (compile-time `sizeof(impl) <= SC_*_SIZE` for every storage type, both bindings) | b01, b02 | `make … size_chk.o` |
| b29 | test | CREATE `tests/runtime/test_thread_scope.c` (scope enter/exit/join, child cancel, nested scopes, cancel order) | b06–b13 | `make -C compiler test-thread-scope` |
| b30 | test | CREATE `tests/runtime/test_thread_deadline.c` (scope deadline, `sleep_ms` woken by cancel, `budget_ms`) | b06–b14 | `make … test-thread-deadline` |
| b31 | test | CREATE `tests/runtime/test_thread_locks.c` (mutex contention, `_nc`, trylock `SC_BUSY`, rwlock writer preference and `try_read` while a writer waits) | b15–b17 | `make … test-thread-locks` |
| b32 | test | CREATE `tests/runtime/test_thread_cond.c` (wait, timeout, cancel, first-mutex binding trap, notify one/all) | b15, b18 | `make … test-thread-cond` |
| b33 | test | CREATE `tests/runtime/test_thread_atomic.c` (all widths and ops, CAS failure writes expected, 4-thread stress, fence) | b19–b21 | `make … test-thread-atomic` |
| b34 | test | CREATE `tests/runtime/test_thread_chan.c` (bounded and rendezvous send/recv, close, drain with `try_recv`, `sc_select` recv/send arms, timeout, default, cancel) | b22–b24 | `make … test-thread-chan` |
| b35 | test | CREATE `tests/runtime/test_thread_hooks.c` (hook called exactly once, already-cancelled returns `SC_CANCELLED` without registering, `off_cancel` waits for a running hook, slot initially NULL, slot destructor once per task) | b25 | `make … test-thread-hooks` |
| b36 | test | CREATE `tests/runtime/test_thread_zero.c` (all-zero storage valid for each type, `SC_*_INIT` equal to zero, destroy of a never-used object, ABI marker, capability macros, `posix`: `PTHREAD_MUTEX_INITIALIZER` is all zero) | b28 | `make … test-thread-zero` |
| b37 | test | CREATE `tests/runtime/test_thread_gc.c` (threads from `sc_task_start` allocate with libgc while another thread collects; skip without libgc) | b12, a14 | `make … test-thread-gc` |
| b38 | review | read; run `make -C compiler test-thread-tsan` | b29–b37 | report only |
| b39 | review | compare posix and c11 behaviours, `spec/bindings.md` §2.4 line by line | b29–b37 | report only |

### Stage M8c: math scaffold, system forwarders, fdlibm f64

Pool size 6. Widths: scaffold 4, code-1 26, test 6, review 2. Note: ported files may exceed 150 lines (mechanical).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c00 | scaffold-0 | CREATE `runtime/math/SOURCE.md`: compare musl libm (MIT), CORE-MATH (MIT, correctly rounded) and an own implementation from published algorithms against: licence acceptable to the user, coverage of every f64/f32 name of `spec/lib/math.md`, accuracy and whether f32 computes in f32, size; recommend one; the orchestrator asks the user to approve before c03 | – | `test -s compiler/runtime/math/SOURCE.md` and recorded user approval |
| c01 | scaffold | EDIT `runtime/include/safec_math.h` (M6's; add any missing declaration, f64+f32, exact set) | a01 | `cc -std=c99 -pedantic -Werror -fsyntax-only -x c runtime/include/safec_math.h` |
| c02 | scaffold | CREATE `runtime/math/fdlibm/fdlibm_priv.h` (`GET_HIGH_WORD`, `GET_LOW_WORD`, `INSERT_WORDS`, `EXTRACT_WORDS64` and float `GET_FLOAT_WORD`/`SET_FLOAT_WORD` over unions, `STRICT_ASSIGN`, `FORCE_EVAL`, internal kernel prototypes `sc_fd_k_sin` … ) | – | `cc -std=c99 -pedantic -Werror -fsyntax-only -x c compiler/runtime/math/fdlibm/fdlibm_priv.h` |
| c03 | scaffold | CREATE `scripts/vendor_math.sh` (pinned commit of the source selected in c00, file list, sha256 check), `runtime/math/upstream/*` (vendored sources), `runtime/math/LICENSE-<source>`, `runtime/math/PROVENANCE.md` (commit, URL, hashes). **Gate: only after the user approved c00's recommendation** | c00 | `sh compiler/scripts/vendor_math.sh --verify` |
| c04 | scaffold | CREATE `mk/rt_math.mk`, `runtime/math/names.def` (the 23 names with arity), `runtime/math/system/fwd.c.in` (template; rule generates `sc_math_NAME.c`/`sc_math_NAMEf.c` per name); archives `libsc_math_fdlibm.a` (flags `-O2 -ffp-contract=off -fno-builtin`), `libsc_math_system.a`, `libsc_math_exact.a` (linked under both bindings, §5.2) | c01 | `make -C compiler build/rt/libsc_math_system.a` |
| c05 | code-1 | CREATE `math/fdlibm/exp.c` (from the selected source's exp) | c01–c03 | `make -C compiler build/rt/math/fdlibm/exp.o` |
| c06 | code-1 | CREATE `math/fdlibm/exp2.c` | c01–c03 | likewise |
| c07 | code-1 | CREATE `math/fdlibm/expm1.c` | c01–c03 | likewise |
| c08 | code-1 | CREATE `math/fdlibm/log.c` | c01–c03 | likewise |
| c09 | code-1 | CREATE `math/fdlibm/log2.c` (with its `k_log` helper `sc_fd_k_log1p.c`) | c01–c03 | likewise |
| c10 | code-1 | CREATE `math/fdlibm/log10.c` | c01–c03 | likewise |
| c11 | code-1 | CREATE `math/fdlibm/log1p.c` | c01–c03 | likewise |
| c12 | code-1 | CREATE `math/fdlibm/pow.c` (Annex F.9.4.4 cases of `spec/lib/math.md`) | c01–c03 | likewise |
| c13 | code-1 | CREATE `math/fdlibm/cbrt.c` | c01–c03 | likewise |
| c14 | code-1 | CREATE `math/fdlibm/hypot.c` | c01–c03 | likewise |
| c15 | code-1 | CREATE `math/fdlibm/atan2.c` | c01–c03 | likewise |
| c16 | code-1 | CREATE `math/fdlibm/atan.c` | c01–c03 | likewise |
| c17 | code-1 | CREATE `math/fdlibm/asin.c` | c01–c03 | likewise |
| c18 | code-1 | CREATE `math/fdlibm/acos.c` | c01–c03 | likewise |
| c19 | code-1 | CREATE `math/fdlibm/sin.c`, `math/fdlibm/cos.c` | c01–c03 | likewise |
| c20 | code-1 | CREATE `math/fdlibm/tan.c` | c01–c03 | likewise |
| c21 | code-1 | CREATE `math/fdlibm/k_sin.c`, `k_cos.c` (`sc_fd_k_sin`, `sc_fd_k_cos`) | c01–c03 | likewise |
| c22 | code-1 | CREATE `math/fdlibm/k_tan.c` | c01–c03 | likewise |
| c23 | code-1 | CREATE `math/fdlibm/rem_pio2.c` (`sc_fd_rem_pio2`) | c01–c03 | likewise |
| c24 | code-1 | CREATE `math/fdlibm/k_rem_pio2.c` (tables) | c01–c03 | likewise |
| c25 | code-1 | CREATE `math/fdlibm/sinh.c`, `cosh.c` | c01–c03 | likewise |
| c26 | code-1 | CREATE `math/fdlibm/tanh.c` | c01–c03 | likewise |
| c27 | code-1 | CREATE `math/fdlibm/asinh.c`, `acosh.c` | c01–c03 | likewise |
| c28 | code-1 | CREATE `math/fdlibm/atanh.c` | c01–c03 | likewise |
| c29 | code-1 | CREATE `tests/runtime/math_ref.h` (reference values: `long double` and system-libm access, ulp distance helpers, deterministic input corpus generator) | c01 | `make -C compiler` |
| c30 | code-1 | CREATE `tests/runtime/math_tol.def` (tolerance in ulp per function, with the selected source's documented bound) | c01 | `make -C compiler` |
| c31 | test | CREATE `tests/runtime/test_math_f64_acc.c` (corpus vs libm within `math_tol.def`) | c05–c30 | `make … test-math-acc` |
| c32 | test | CREATE `tests/runtime/test_math_f64_special.c` (every special-value sentence of `spec/lib/math.md`: pow/atan2/hypot/log/exp/trig/hyperbolic edge cases, signed zeros, NaN, subnormals) | c05–c30 | `make … test-math-special` |
| c33 | test | CREATE `tests/runtime/mkgolden.c`, `tests/runtime/golden/math_f64.txt` (hex bit patterns for a fixed corpus), `tests/runtime/test_math_golden.c` | c05–c30 | `make … test-math-golden` |
| c34 | test | CREATE `tests/runtime/test_math_system.c` (forwarders agree bit for bit with libm; exported names) | c04 | `make … test-math-system` |
| c35 | test | CREATE `tests/runtime/check_math_pure.sh` (`nm -u` of `libsc_math_fdlibm.a` empty; no `errno`, `feraise`; one function per object) | c05–c28 | `make … check-math-pure` |
| c36 | test | CREATE `tests/runtime/check_math_det.sh` (golden test built at `-O0 -O2 -O3` and with clang if present: identical output) | c33 | `make … check-math-det` |
| c37 | review | read ports against upstream, licence notices kept | c31–c36 | report only |
| c38 | review | `make -C compiler test` and the sanitised runs | c31–c36 | report only |

### Stage M8d: fdlibm f32 twins

Pool size 6. Widths: code-1 26, test 4, review 1. Needs c01–c04 merged. Same rules as M8c; `done when` for ports is `make -C compiler build/rt/math/fdlibm/NAMEf.o`; the three last code tasks (d24–d26) build the f32 corpus, golden generator and tolerance table. `tests/runtime/golden/math_f32.txt` itself is produced by d29.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | code-1 | CREATE `math/fdlibm/expf.c` | c01–c04 | `make -C compiler build/rt/math/fdlibm/expf.o` |
| d02 | code-1 | CREATE `math/fdlibm/exp2f.c` | c01–c04 | likewise |
| d03 | code-1 | CREATE `math/fdlibm/expm1f.c` | c01–c04 | likewise |
| d04 | code-1 | CREATE `math/fdlibm/logf.c` | c01–c04 | likewise |
| d05 | code-1 | CREATE `math/fdlibm/log2f.c` | c01–c04 | likewise |
| d06 | code-1 | CREATE `math/fdlibm/log10f.c` | c01–c04 | likewise |
| d07 | code-1 | CREATE `math/fdlibm/log1pf.c` | c01–c04 | likewise |
| d08 | code-1 | CREATE `math/fdlibm/powf.c` | c01–c04 | likewise |
| d09 | code-1 | CREATE `math/fdlibm/cbrtf.c` | c01–c04 | likewise |
| d10 | code-1 | CREATE `math/fdlibm/hypotf.c` | c01–c04 | likewise |
| d11 | code-1 | CREATE `math/fdlibm/atan2f.c` | c01–c04 | likewise |
| d12 | code-1 | CREATE `math/fdlibm/atanf.c` | c01–c04 | likewise |
| d13 | code-1 | CREATE `math/fdlibm/asinf.c` | c01–c04 | likewise |
| d14 | code-1 | CREATE `math/fdlibm/acosf.c` | c01–c04 | likewise |
| d15 | code-1 | CREATE `math/fdlibm/sinf.c`, `cosf.c` (shared sincos helper `sc_fd_sincosf_k.h` is scaffold-free: a header inside this task) | c01–c04 | likewise |
| d16 | code-1 | CREATE `math/fdlibm/tanf.c` | c01–c04 | likewise |
| d17 | code-1 | CREATE `math/fdlibm/k_sinf.c`, `k_cosf.c` | c01–c04 | likewise |
| d18 | code-1 | CREATE `math/fdlibm/k_tanf.c` | c01–c04 | likewise |
| d19 | code-1 | CREATE `math/fdlibm/rem_pio2f.c` (uses `sc_fd_k_rem_pio2` of c24) | c01–c04 | likewise |
| d20 | code-1 | CREATE `math/fdlibm/sinhf.c`, `coshf.c` | c01–c04 | likewise |
| d21 | code-1 | CREATE `math/fdlibm/tanhf.c` | c01–c04 | likewise |
| d22 | code-1 | CREATE `math/fdlibm/asinhf.c`, `acoshf.c` | c01–c04 | likewise |
| d23 | code-1 | CREATE `math/fdlibm/atanhf.c` | c01–c04 | likewise |
| d24 | code-1 | CREATE `tests/runtime/math_corpus32.h` (fixed f32 corpus) | c29 | `make -C compiler` |
| d25 | code-1 | CREATE `tests/runtime/mkgolden32.c` | c33 | `make -C compiler build/tools/mkgolden32` |
| d26 | code-1 | CREATE `tests/runtime/math_tol32.def` (ulp table) | c30 | `make -C compiler` |
| d27 | test | CREATE `tests/runtime/test_math_f32_acc.c` | d01–d26, c29, c30 | `make … test-math-acc32` |
| d28 | test | CREATE `tests/runtime/test_math_f32_special.c` | d01–d26 | `make … test-math-special32` |
| d29 | test | CREATE `tests/runtime/golden/math_f32.txt`, `tests/runtime/test_math_golden32.c` | d01–d26 | `make … test-math-golden32` |
| d30 | test | CREATE `tests/runtime/check_math_pure32.sh` (no undefined symbols; reads the set of names from `names.def` and asserts every `NAMEf` has an object) | d01–d26 | `make … check-math-pure32` |
| d31 | review | check that no f32 function silently relies on `double` intermediates where `spec/lib/math.md` says `f32` computes in `f32` (Open question 13) | d27–d30 | report only |

### Stage M8e: exact operations

Pool size 5. Widths: code-1 15, test 4, review 1. Needs c01–c04. Files under `runtime/math/exact/`, each task creates `NAME.c` and `NAMEf.c`; plain C99, no libm, no fenv, round-to-nearest assumed.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e01 | code-1 | `sqrt.c`, `sqrtf.c` (bit-by-bit correctly rounded integer algorithm) | c01, c04 | `make -C compiler build/rt/math/exact/sqrt.o` |
| e02 | code-1 | `fabs.c`, `fabsf.c`, `copysign.c`, `copysignf.c` | c01, c04 | likewise |
| e03 | code-1 | `floor.c`, `floorf.c` | c01, c04 | likewise |
| e04 | code-1 | `ceil.c`, `ceilf.c` | c01, c04 | likewise |
| e05 | code-1 | `trunc.c`, `truncf.c` | c01, c04 | likewise |
| e06 | code-1 | `round.c`, `roundf.c` (halfway away from zero) | c01, c04 | likewise |
| e07 | code-1 | `round_even.c`, `round_evenf.c` | c01, c04 | likewise |
| e08 | code-1 | `fmod.c`, `fmodf.c` (exact, integer shift-subtract) | c01, c04 | likewise |
| e09 | code-1 | `fmin.c`, `fminf.c`, `fmax.c`, `fmaxf.c` (IEEE 754-2019 `minimumNumber`/`maximumNumber`, `-0 < +0`, NaN ignored) | c01, c04 | likewise |
| e10 | code-1 | `fma.c` (exact via 128-bit integer significand arithmetic, one rounding) | c01, c04 | likewise |
| e11 | code-1 | `fmaf.c` (exact; no double-rounding through `double`) | c01, c04 | likewise |
| e12 | code-1 | `ldexp.c`, `ldexpf.c` (one rounding when the result is subnormal) | c01, c04 | likewise |
| e13 | code-1 | `frexp.c`, `frexpf.c` (zero, infinity, NaN give `(x, 0)` per math.md) | c01, c04 | likewise |
| e14 | code-1 | `modf.c`, `modff.c` | c01, c04 | likewise |
| e15 | code-1 | CREATE `tests/runtime/math_exact_ref.h` (integer/`long double` reference) | c29 | `make -C compiler` |
| e16 | test | `tests/runtime/test_math_exact_round.c` (floor ceil trunc round round_even, signed zeros, ties, huge values) | e03–e07, e15 | `make … test-math-exact-round` |
| e17 | test | `tests/runtime/test_math_exact_arith.c` (sqrt, fmod, fma, fmaf, ldexp, frexp, modf on corpus, bit exact) | e01, e08, e10–e15 | `make … test-math-exact-arith` |
| e18 | test | `tests/runtime/test_math_exact_minmax.c` (fmin/fmax/copysign/fabs incl. NaN and zeros) | e02, e09 | `make … test-math-exact-minmax` |
| e19 | test | `tests/runtime/check_exact_pure.sh` (`nm -u` empty, no `fenv`) | e01–e14 | `make … check-exact-pure` |
| e20 | review | compare with `spec/bindings.md` §5.2 "exact operations" and `spec/lib/math.md` | e16–e19 | report only |

### Stage M8f: driver configuration (C compiler identity, macro hash, FP flags, E409, ld messages, binding table, presets)

Pool size 3. Widths: scaffold 2, code-1 11, code-2 3, test 6, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| f01 | scaffold | CREATE `src/driver/ccid.h`, `fpflags.h`, `ldmsg.h`, `bindtab.h` (Interfaces; verify `base/hash.h` has `sha256_hex`, else add task f00 in `src/base/hash.c` + `tests/unit/test_hash.c` first) | – | `make -C compiler` |
| f02 | scaffold | CREATE `tests/tools/fakecc.sh` (prints `--version`, a macro dump chosen by `$FAKECC_MACROS`/`$FAKECC_FAMILY`, accepts any other flags, copies input to output for `-c`), `tests/driver/README` ; `tests/driver/fixtures/ld_gnu.txt`, `ld_lld.txt` (captured samples: undefined `sc_platform_trap`, `sc_thread_abi_1`, duplicate symbol) | – | `sh compiler/tests/tools/fakecc.sh --version` |
| f03 | code-1 | CREATE `src/driver/ccid.c` (probe via `posix_spawn`/`popen` with `--version` and `-dM -E -x c /dev/null` plus the build flags; family detection) | f01 | `make -C compiler` |
| f04 | code-1 | CREATE `src/driver/ccid_hash.c` (`ccid_hash_macros`: normalise, sort, SHA-256) | f01 | `make -C compiler` |
| f05 | code-1 | CREATE `src/driver/fpflags.c` (family table, MSVC 1930 split, unknown-family warning text) | f01 | `make -C compiler` |
| f06 | code-1 | CREATE `src/driver/fprefuse.c` (`fp_refused`, `fp_scan`; exact forms plus `-Ofast`; `-fno-fast-math` and `-Os` accepted; options inside `-Wl,`/`-Xlinker` ignored) | f01 | `make -C compiler` |
| f07 | code-1 | CREATE `src/driver/ldmsg.c` (GNU ld `undefined reference to`, `multiple definition of`; lld `undefined symbol:`, `duplicate symbol:`; `ld_hook_name`) | f01 | `make -C compiler` |
| f08 | code-1 | CREATE `src/driver/bindtab.c` (table of all bindings with archives and libs: `posix` → `libsc_thread_posix.a -lpthread`, `boehm` → `libsc_gc_boehm.a -lgc`, `fdlibm`, `system` → `-lm`, …) | f01 | `make -C compiler` |
| f09 | code-1 | CREATE `src/driver/bindcaps.c` (`bind_macros`: scan `#define SC_… 0\|1` and `SC_THREAD_PARALLEL` from the binding's header) | f01 | `make -C compiler` |
| f10 | code-1 | CREATE `src/driver/bindsel.c` (`bind_select`: options over preset defaults, `single` fallback, unknown names) | f01 | `make -C compiler` |
| f11 | code-1 | CREATE `targets/arm32-none.target` | – | `build/safec --check-target targets/arm32-none.target` (if M6 has no such flag, `build/test_target` unit run in f17) |
| f12 | code-1 | EDIT `targets/linux-x86_64.target` (add any missing key: `math`, `entropy`, `poll_interval_ms`, `c_*`) | – | same |
| f13 | code-1 | EDIT `targets/linux-aarch64.target` (same audit) | – | same |
| f14 | code-1 | CREATE `src/driver/cc_args.c` (`cc_args_build`: assemble the C compiler argv: standard flags, `FpPlan`, `-I`, user C flags from `--cc-flag=OPT` and `$SAFEC_CFLAGS`, the target file's flags; E409 via `fp_scan` before any process starts) | f01 | `make -C compiler` |
| f15 | code-2 | EDIT `src/driver/config.c` (record `cc.*`, `fp.flags`, caps and `math` in the canonical key-sorted configuration text; hash over it; `config_has_constants(const Config*)` fed by `bindcaps`) | f03–f10 | `make -C compiler test` |
| f16 | code-2 | EDIT `src/driver/cc.c` (build argv through `cc_args_build`; map linker output through `ld_parse` to E406; forward the report warnings) | f05–f07, f14 | `make -C compiler test` |
| f17 | code-2 | EDIT `src/driver/options.c` (M0c flag table rows: options `--gc-binding --thread-binding --os-binding --math-binding --cc --cc-flag`, `$SAFEC_HOME` toolchain root, `--check-target`) | f10 | `make -C compiler test` |
| f18 | test | CREATE `tests/unit/test_ccid.c` (fake gcc/clang/unknown/MSVC identities; macro order independence; change of one macro changes the hash) | f03, f04 | `make -C compiler test` |
| f19 | test | CREATE `tests/unit/test_fpflags.c` (family table, E409 for each of the six options incl. in target-file flags, `-fno-fast-math` accepted) | f05, f06 | `make -C compiler test` |
| f20 | test | CREATE `tests/unit/test_ldmsg.c` (fixtures; hook names; ABI markers) | f07 | `make -C compiler test` |
| f21 | test | CREATE `tests/unit/test_bind.c` (table, macros read from the real headers of `runtime/include` and `thread/*/safec_thread_conf.h`, selection defaults per preset, `HAS_*` matrix) | f08–f10, b02 | `make -C compiler test` |
| f22 | test | CREATE `tests/unit/test_targets.c` (three presets parse; unknown key; `poll_interval_ms = 0`) | f11–f13 | `make -C compiler test` |
| f23 | test | CREATE `tests/driver/stale_cc.sh` (two-unit program built with a fake `CC`; changing `FAKECC_MACROS` makes both units stale and rebuilt, no error; the report shows both sides) | f15–f17, M2 staleness | `sh compiler/tests/driver/stale_cc.sh` |
| f24 | review | read; compare fp table with `spec/modules-and-tooling.md` §5 | f18–f23 | report only |

### Stage M8g: capability summaries, `.sci` sections, E214

Pool size 4. Widths: scaffold 3, code-1 13, code-2 5, test 7, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| g01 | scaffold | CREATE `src/caps/caps.h`, `src/link/cgraph.h`, `src/link/link.h` (Interfaces; link.h is used by M8h, written here so the Makefile covers both directories once) | – | `make -C compiler` |
| g02 | scaffold | CREATE `mk/caps.mk`, `mk/link.mk` (wildcard libs `build/libcaps.a`, `build/liblink.a` from `src/caps/*.c`, `src/link/*.c`; no Makefile edit; unit tests in `tests/unit/` link `$(wildcard build/lib*.a)` in a `--start-group`); no placeholder files: both directories get real sources in code-1 | g01 | `make -C compiler` |
| g03 | scaffold | CREATE `tests/link/README`, directories `tests/link/home/std/`, `tests/link/home/targets/` (symlink or copy of `targets/`), `tests/link/cases/` | – | `ls compiler/tests/link/home` |
| g04 | code-1 | CREATE `src/caps/caps.c` (`cap_name`, `cap_parse`, `cap_list`, `caps_selected`) | g01 | `make -C compiler` |
| g05 | code-1 | CREATE `src/caps/capmap.c` (prefix table, exact libc table, intrinsic table; data-driven) | g01 | `make -C compiler` |
| g06 | code-1 | CREATE `src/caps/capmsg.c` (E214 message: item, capability, option or target key, fix-it; uses `diag_note`/`diag_fix` or falls back to message text) | g01 | `make -C compiler` |
| g07 | code-1 | CREATE `src/caps/exempt.c` (`unit_exempt`) | g01 | `make -C compiler` |
| g08 | code-1 | CREATE `src/link/cgraph.c` (node table keyed by unit+cname, edges, `cg_edge_ext`) | g01 | `make -C compiler` |
| g09 | code-1 | CREATE `src/link/closure.c` (`cg_close`: iterative Tarjan SCC, imported callees from `SumTab`) | g01 | `make -C compiler` |
| g10 | code-1 | CREATE `src/link/sumtab.c` (build `SumTab` over loaded interfaces) | g01 | `make -C compiler` |
| g11 | code-1 | CREATE `src/link/sci_fnsum.c` (`sci_fnsum_write`, `@defs` writer) | g01 | `make -C compiler` |
| g12 | code-1 | CREATE `src/link/sci_fnsum_read.c` (`sci_fnsum_read`, `@defs` reader, error on malformed lines with E404) | g01 | `make -C compiler` |
| g13 | code-1 | CREATE `src/caps/cgbuild.c` (walk one monomorphic `Body`: direct callees, function-value operands, drop calls, foreign references through `capmap_symbol`, `box`/`gc` of GC-carrying types, `sir_stmt_caps` extension point) | g01 | `make -C compiler` |
| g14 | code-1 | CREATE `src/caps/cgunit.c` (iterate non-generic functions and mono instances, assign `CG_EXTERN`/`CG_STATIC`, call `cgbuild`, then `cg_close`) | g01 | `make -C compiler` |
| g15 | code-1 | CREATE `src/caps/capuse.c` (E214 over program-unit functions: each call/function-value edge whose callee closed set meets `~caps_selected`; reduced summary after reporting) | g01 | `make -C compiler` |
| g16 | code-1 | CREATE `src/caps/capuse_gen.c` (static pass over generic SIR bodies as written; instance pass for dispatched edges with the instantiating call as position) | g01 | `make -C compiler` |
| g17 | code-1 | CREATE `src/caps/gcuse.c` (`gc(T)`, `gc.*`, `Dyn`, `pragma(dynamic)` first use per unit; E214 with fix-it `--gc-binding=boehm`) | g01 | `make -C compiler` |
| g18 | code-2 | CREATE `src/caps/pass.c` (`caps_unit_check`: order gcuse, cgunit, capuse; adds capability bits to M6's `@fnsum` records through `sumry.h` and writes `@defs` into the unit's interface) | g04–g17 | `make -C compiler` |
| g19 | code-2 | EDIT `src/driver/compile.c` (call `caps_unit_check` after mono, before C emission; interface write includes the sections) | g18 | `make -C compiler test` |
| g20 | code-2 | EDIT `src/sema/interface.c` only if M2's section mechanism lacks unknown-section preservation (otherwise the task is closed with a note) | g11, g12 | `make -C compiler test` |
| g21 | code-2 | CREATE `tests/link/home/std/os.sc`, `std/cli.sc` (fixture units: `args`, `cwd`, `parse` without capability, `parse_or_exit` calling `os.args`) | g03 | `build/safec compile tests/link/home/std/cli.sc` with `SAFEC_HOME=tests/link/home` |
| g22 | code-2 | CREATE `tests/link/home/std/fs.sc`, `std/proc.sc`, `std/net.sc`, `std/time.sc` (one function each calling an `extern "C"` `sc_<family>_*` symbol; a generic wrapper; a function returning a function value) | g03 | likewise |
| g23 | code-2 | CREATE `tests/link/home/std/io.sc` (`println` using `fwrite`: `c_stdio`), `std/setjmp.sc` (`c_setjmp`), `std/lang.sc` (`exit`: `c_stdlib`, `clock`: `c_time`), `std/dyn.sc` (function using `gc.new` internally) | g03 | likewise |
| g24 | test | CREATE `tests/unit/test_caps.c` (names, parse, `caps_selected` per preset) | g04 | `make -C compiler test` |
| g25 | test | CREATE `tests/unit/test_capmap.c` (prefix and exact tables, `sc_stdio_lock`, libc names, unknown → 0) | g05 | `make -C compiler test` |
| g26 | test | CREATE `tests/unit/test_closure.c` (chain, diamond, self recursion, mutual recursion SCC, imported summary, unknown callee) | g08–g10 | `make -C compiler test` |
| g27 | test | CREATE `tests/unit/test_fnsum_io.c` (write/read round trip, malformed input, determinism) | g11, g12 | `make -C compiler test` |
| g28 | test | CREATE `tests/unit/test_cgbuild.c` (hand-built SIR bodies: direct call, fn value, drop, foreign ref, box of GC-carrying type) | g13, g14 | `make -C compiler test` |
| g29 | test | CREATE `tests/link/cases/err_E214_fs_none.sc`, `err_E214_gc_new_none.sc`, `ok_import_only_none.sc` (smoke set; the full suite is M8i) | g19, g21–g23 | `sh compiler/tests/run.sh link` |
| g30 | test | CREATE `tests/link/cases/ok_cli_parse_none.sc`, `err_E214_cli_parse_or_exit_none.sc` (library exemption: error at the user's call, none inside `std/cli`) | g19, g21 | `sh compiler/tests/run.sh link` |
| g31 | review | read; check R2, R3, R6, R8 | g24–g30 | report only |

### Stage M8h: linked set, program init, link checks, driver integration, multi-unit programs

Pool size 4. Widths: scaffold 2, code-1 10, code-2 3, test 9, review 2. Needs M8g and M8f merged for code; end-to-end tests need M8a–M8e.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| h01 | scaffold | CREATE `tests/link/multi/README`, `tests/link/multi/lib/` (wrapper library: `shapes.sc`, `geom.sc`), `tests/link/multi/p1/` skeleton (units `main.sc`, `util.sc`, `types.sc`) | – | `ls compiler/tests/link/multi` |
| h02 | scaffold | CREATE `tests/link/tools/mkhand.sh` (copies compiled `.sci`, appends or edits records for hand-assembled link failures), `tests/link/tools/nmcheck.sh` (`nm` presence/absence assertions) | – | `sh compiler/tests/link/tools/nmcheck.sh --self-test` |
| h03 | code-1 | CREATE `src/link/linkset.c` (`linkset_compute`: reach from root, selected ∩ used, thread rule of Q144, stubs for unselected families) | g08–g10 | `make -C compiler` |
| h04 | code-1 | CREATE `src/link/pairs.c` (`pairs_check` table) | g01 | `make -C compiler` |
| h05 | code-1 | CREATE `src/link/proginit.c` (`proginit_emit`) | g01 | `make -C compiler` |
| h06 | code-1 | CREATE `src/link/coherence.c` (`link_check_coherence`: group by requirement, index by head, overlap and determining rules; E506 with both units) | M4 `reqs.h` | `make -C compiler` |
| h07 | code-1 | CREATE `src/link/cnames.c` (`link_check_cnames`; strong vs instance; E406) | g11 | `make -C compiler` |
| h08 | code-1 | CREATE `src/link/prelude_chk.c` (`link_check_prelude`), `src/link/proofs_chk.c` (`link_check_proofs` returning 0, documented) | g01 | `make -C compiler` |
| h09 | code-1 | CREATE `src/link/report.c` (`link_report`: configuration, bindings with linked/selected/used, math binding, `std/target` constants, cinclude both sides, "constant time: best effort" when `hash.ct_eq` is in the reached set, FP warning) | g01, f05 | `make -C compiler` |
| h10 | code-1 | CREATE `src/link/loadprog.c` (collect interfaces of the closure in dependency order, merge `@fnsum`/`@defs` into the whole graph, detect configuration mismatch → rebuild or E406 for hand-assembled) | g10–g12 | `make -C compiler` |
| h11 | code-1 | CREATE `src/link/plan.c` (`link_plan`: run checks, compute set, archives in the fixed order thread, gc, os none-stubs, math, platform, mem, `-u` pins, libs, objects, init file) | g01, f08 | `make -C compiler` |
| h12 | code-2 | CREATE `src/driver/linkcmd.c` (`cmd_link_program`: write `sc_program_init.c`, compile it, call the C compiler/linker, feed output to `ld_parse`; exit codes of rules.md D.2) | h03–h11, f16 | `make -C compiler` |
| h13 | code-2 | EDIT `src/driver/link.c` (delegate to `cmd_link_program`) | h12 | `make -C compiler test` |
| h14 | code-2 | EDIT `src/driver/build.c` (closure order, stale rebuild on configuration change, then link) | h12 | `make -C compiler test` |
| h15 | test | CREATE `tests/unit/test_linkset.c` (reach, SCC, selected ∩ used table, OS implies thread, stubs) | h03 | `make -C compiler test` |
| h16 | test | CREATE `tests/unit/test_proginit.c` (8 subsets, golden text under `tests/unit/golden/proginit_*.c`, each compiled with `cc -std=c99 -Wall -Wextra -pedantic -Werror -fsyntax-only`) | h05 | `make -C compiler test` |
| h17 | test | CREATE `tests/unit/test_coherence.c` (table: `R(Vec(T))` vs `R(Vec(i32))`, `R(T)` overlaps all, lifetimes ignored, wrapper forms do not unify, `Iterator`/`IntoIter`/`Deref`/`AsSlice` determining, same-unit duplicate) | h06 | `make -C compiler test` |
| h18 | test | CREATE `tests/unit/test_cnames.c`, `tests/unit/test_pairs.c` | h04, h07 | `make -C compiler test` |
| h19 | test | CREATE `tests/link/cases/ok_multi_p1.sh` plus `p1/*.sc` (three units, a generic instantiated in two units, a wrapper library via `-I`; runs and checks output) | h12–h14, h01 | `sh compiler/tests/run.sh link` |
| h20 | test | CREATE `tests/link/cases/err_E506_hand.sh` (hand-assembled overlap), `err_E406_dupname.sh` (two units exporting one extern name) | h12–h14, h02 | `sh compiler/tests/run.sh link` |
| h21 | test | CREATE `tests/link/cases/ok_linked_set.sh` (programs in 4 variants: nothing used with everything selected; foreign `sc_mutex_lock` use; `gc.new` with boehm; `sc_os_cwd` use; `nm` assertions; run the binary) | h12–h14, h02, a–b, c milestones merged | `sh compiler/tests/run.sh link` |
| h22 | test | CREATE `tests/link/cases/ok_math_bindings.sh` (`unsafe fn sc_math_sin` called under `--math-binding=fdlibm` and `system`; results printed; fdlibm binary has no `libm` dependency by `ldd`) | h12–h14, c merged | `sh compiler/tests/run.sh link` |
| h23 | test | CREATE `tests/link/cases/err_E409_fastmath.sh` (six options, plus `-fno-fast-math` accepted), `err_E406_hook_missing.sh` for a hosted override that removes the hook | h12–h14, f19 | `sh compiler/tests/run.sh link` |
| h24 | review | read; run `make -C compiler test` and the link suite twice (determinism of `sc_program_init.c`) | h15–h23 | report only |
| h25 | review | compare against `spec/modules-and-tooling.md` §5 "Program checks" and "Producing the executable" | h15–h23 | report only |

### Stage M8i: freestanding preset, E214 suite, conformance, docs

Pool size 3. Widths: scaffold 2, code-1 2, test 16, review 2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| i01 | scaffold | CREATE `tests/freestanding/host-fs.target`, `tests/freestanding/rt_x86_64.c` (`_start`, raw `write`/`exit_group` syscalls, `print_i32`, `sc_platform_trap` writing the line to fd 2, `sc_platform_abort` exiting 134), `tests/freestanding/run.sh` (build one example: compile, link `-ffreestanding -nostdlib -static` with `libsc_mem.a`, run, compare) | – | `sh compiler/tests/freestanding/run.sh --self-test` |
| i02 | scaffold | CREATE `tests/freestanding/hooks_user.c` (hooks that record the message into a buffer printed at abort, used by the trap tests) | – | `cc -std=c99 -ffreestanding -fsyntax-only compiler/tests/freestanding/hooks_user.c` |
| i03 | code-1 | CREATE `src/driver/freestanding.c` (when `hosted=false`: `-ffreestanding -nostdlib`, require hooks, add `libsc_mem.a` unless `c_mem`, entropy hook check, no crt; the hooks check is the linker E406 of M8f, with an up-front check that a user object defines `sc_platform_trap` when one is on the command line) | f16, h12 | `make -C compiler` |
| i04 | code-1 | EDIT `src/driver/linkcmd.c` (call `freestanding_plan` when not hosted) | i03 | `make -C compiler test` |
| i05 | test | CREATE `tests/freestanding/cases/ok_print.sh` (`spec/examples/print.sc` with `print_i32` from `rt_x86_64.c`; output `84` `7` `168`) | i01–i04 | `sh compiler/tests/freestanding/run.sh ok_print` |
| i06 | test | CREATE `tests/freestanding/cases/ok_mmio.sh` (`book/examples/ch-12/unsafe_mmio.sc`; exit status 42) | i01–i04 | likewise |
| i07 | test | CREATE `tests/freestanding/cases/trap_bounds.sh`, `trap_explicit.sh`, `trap_div_zero.sh` (the user hook receives the whole Q160 line `file:line:col: trap: kind` ending in `\n`; no drop or `defer` ran after) | i01–i04, i02 | likewise |
| i08 | test | CREATE `tests/freestanding/cases/err_E406_no_hook.sh` (link without `sc_platform_trap`: E406 naming the hook) | i01–i04 | likewise |
| i09 | test | CREATE `tests/freestanding/cases/ok_memstar.sh` (struct copy, array init, `c_mem=false`: `libsc_mem.a` members linked, no libc `mem*`; with `c_mem=true` not linked) | i01–i04 | likewise |
| i10 | test | CREATE `tests/freestanding/cases/ok_math_fs.sh` (extern `sc_math_*` calls with fdlibm and exact ops linked into a `-nostdlib` binary; prints bit patterns equal to the golden) | i01–i04 | likewise |
| i11 | test | CREATE `tests/freestanding/cases/ok_cli_import.sh` (imports fixture `std/cli`, calls only `parse`, builds; `--os-binding=none`, nothing of the OS family linked; `nm` check) | i01–i04, g21 | likewise |
| i12 | test | CREATE `tests/freestanding/cases/nolibc.sh` (`nm -u` of every final object and linked member of the above is empty or in the allowed list `memcpy memmove memset memcmp` only when `c_mem=true`) | i05–i11 | likewise |
| i13 | test | CREATE `tests/freestanding/arm32_syntax.sh` (generate C for the examples with `arm32-none`, `cc -m32 -malign-double -ffreestanding -std=c99 -Wall -Wextra -pedantic -Werror -fsyntax-only`, or `arm-none-eabi-gcc` when found; prints "skipped" if neither works) | i01–i04, f11 | `sh compiler/tests/freestanding/arm32_syntax.sh` |
| i14 | test | CREATE `tests/link/cases/err_E214_{os_args,os_cwd,fs_read_dir,proc_spawn,net_connect,time_now}_none.sc` (six, one per family call, `// expect: E214 line N`) | g19, g21–g23 | `sh compiler/tests/run.sh link` |
| i15 | test | CREATE `tests/link/cases/err_E214_{transitive_helper,generic_instance,fn_value,through_two_units}_none.sc` (four) and `ok_no_cascade.sc` (one report per use) | g19, g22 | likewise |
| i16 | test | CREATE `tests/link/cases/err_E214_{setjmp,stdio,stdlib_exit,time_clock}_nocap.sc` (target field false) and `ok_c_mem_false.sc` (no E214) | g19, g23 | likewise |
| i17 | test | CREATE `tests/link/cases/err_E214_{gc_type,gc_new,gc_zeroed,gc_try_new,gc_from_box,Dyn,pragma_dynamic,dyn_fn_call}_gcnone.sc` (eight), `ok_gc_boehm_use.sc`, `ok_has_gc_branch.sc` (untaken `when (target.HAS_GC)`) | g19, g23 | likewise |
| i18 | test | CREATE `tests/link/cases/ok_has_constants.sh` (prints `HAS_*` per preset and binding; compare with the matrix of `spec/lib/target.md` §3) | f21 | `sh compiler/tests/run.sh link` |
| i19 | test | CREATE `docs/interface-format-m8.md` (section `@defs` and the capability fields of `@fnsum`; `@fnsum` itself is M6's, `@config` is M2's; the orchestrator folds it into `interface-format.md`), `docs/runtime.md` (binding layout, build modes, adding a binding, vendoring the math source) | all | `test -s compiler/docs/runtime.md && test -s compiler/docs/interface-format-m8.md` |
| i20 | test | CREATE `tests/qrows.d/m8.txt` (waivers only, if any; the tests above carry `// q:` tags for Q144 link part, Q148, Q158, Q171, Q172, Q176) | i05–i18 | `make -C compiler qcheck` |
| i21 | review | run the whole of `make -C compiler test`, the three runtime sanitizer modes and the freestanding suite on a clean tree | i05–i20 | report only |
| i22 | review | spec compliance sweep against `spec/bindings.md` and `spec/modules-and-tooling.md` §5; list differences for the Open questions | i05–i20 | report only |

### Totals

| Stage | Tasks | Max width (batch) | Pool |
|---|---|---|---|
| M8a | 20 | 9 | 4 |
| M8b | 39 | 23 | 5 |
| M8c | 39 | 26 | 6 |
| M8d | 31 | 26 | 6 |
| M8e | 20 | 15 | 5 |
| M8f | 24 | 11 | 3 |
| M8g | 31 | 13 | 4 |
| M8h | 25 | 10 | 4 |
| M8i | 22 | 16 | 3 |
| **M8** | **251** | **26** | up to 6 per run; at most three runs in parallel |

Parallel width of the milestone: after M8a scaffold up to five stages can run side by side (b, c, f, g, plus the rest of a), about 15 workers if the orchestrator allows several pools.

## Open questions

These go to `compiler/docs/spec-issues.md` (an orchestrator action).

1. **E214 and library units (spec/bindings.md §1.4, §1.5, Q171).** The spec puts E214 at the use in "the program being built" and says a freestanding program may import `std/cli`, but does not say how `std/cli` itself is checked when the OS binding is `none`. Implemented: units in the toolchain `std` directory and compiler-provided units are exempt (summaries recorded, no E214 inside); every other unit, wrapper libraries found by `-I` included, is a program unit.
2. **Capability origin (Q171, Q172).** Spec says summaries come "from the call graph and the imported interfaces" but not how a foreign call is attributed to a capability (`fwrite` to `c_stdio`, `exit` to `c_stdlib`, `setjmp` to `c_setjmp`). Implemented: a symbol-name table in `capmap.c`; alternative would be an attribute in the module source.
3. **GC binding C names (bindings §4.2–§4.4: "not fixed by a decision yet").** Resolved in the reconcile: M6 declares `sc_gc_init`, `sc_gc_alloc`, `sc_gc_try_alloc`, `sc_gc_alloc_traced`, `sc_gc_try_alloc_traced`, `sc_gc_free_traced`, `sc_gc_thread_register`, `sc_gc_thread_unregister` in `safec_gc.h`; M8 implements them. The spec should still record the names.
4. **Thread × GC pairing (bindings §1.6 "rejected at link time").** No error code and no mechanism are given. Implemented: E406 and a table, plus `-u` pins for the weak thread-registration references.
5. **`PATH` bindings** (`--thread-binding=PATH`, `--os-binding=PATH`): the spec does not say what PATH is (header, directory, archive). M8 reads capability macros from `PATH/include/*.h` and links `PATH/*.a` as a minimal form; semantics not fixed.
6. **User C flags and E409 (modules-and-tooling §5).** The spec lists "command line, user's flags, target file" as sources of refused options, but the target-file key set contains no flags key and no option name for user flags exists. Implemented: `--cc-flag=OPT` (repeatable) and `$SAFEC_CFLAGS`; the target file is scanned if a future key carries flags.
7. **Cross compiler for arm32-none.** The preset format has no compiler or flag key, so `-mcpu`, `-mthumb` and the compiler name come from the user (`--cc`, `--cc-flag`). Plan proposes no new key.
8. **Vtables and address-taken items (bindings §1.4).** "Taking a function's address counts as using it" is applied also to vtable construction for `dyn_*` coercions; the spec does not mention vtables.
9. **Reachability roots.** Roots are `main` (and `test` items in test mode). The spec does not say what roots a library link (`sc_program_init` for a C host, `pub extern "C"` exports) uses; plan treats exported `extern "C"` functions as roots when no `main` exists.
10. **Format of the stub trap line.** Spec: stubs trap with "binding not selected" and the family name; the §14.4 line format assumes a source position. Implemented: `none-stub: trap: explicit: binding not selected: FAMILY (FN)`.
11. **Names of the exact math C functions.** `spec/bindings.md` §5.2 names only the transcendentals; `spec/lib/math.md` says exact operations are `sc_math_*` in libsafec. Plan uses `sc_math_` plus the C name (`sc_math_round_even`), and lowers classification and bit access to `union` reads in SafeC (`math.md` Safety), so no C function for them.
12. **f32 functions "computed in f32" (math.md, Accuracy).** Some candidate sources (e.g. FreeBSD msun, musl) use `double` intermediates in several float functions. The text says f32 functions compute in f32, not f64 then rounded; either the sentence means each call is one IEEE operation of its type, or such sources need f32-only rewrites. Part of task c00's comparison.
13. **Provenance and licence of the math code.** Not named by the spec. FreeBSD msun was rejected by the user. Task c00 compares musl libm (MIT), CORE-MATH (MIT) and an own implementation; vendoring waits for the user's approval of the recommendation.
14. **Zero-valued platform lock.** `spec/bindings.md` §2.2 requires all-zero storage to be a valid unlocked mutex, but POSIX does not guarantee `PTHREAD_MUTEX_INITIALIZER` is all zero. True on glibc and musl (tested at build); `c11` lazily initialises. A target where it fails needs a different strategy.
15. **Configuration hash content and order.** The spec lists what is recorded but not a canonical serialisation. Implemented: key-sorted `key=value` text hashed with SHA-256.
16. **Prelude hash mismatch (program check 4).** No error code is given; a mismatch means stale units (rebuild) or a hand-assembled link (E406); implemented as E406 at link, silent rebuild at build.
17. **Program checks 3 and 5** (proof dependencies, gate level) read M7 records and are left to M7; `link_check_proofs` is a stub that passes.
18. **"First use" of E214 for GC features** (per unit or per program): implemented per unit (one diagnostic per unit), so a multi-unit program reports once per offending unit.
19. **`cat`-free examples** (parent plan M8 pass condition): read as "examples that do not need the OS binding or libc": `spec/examples/print.sc` (needs a host `print_i32`), `book/examples/ch-12/unsafe_mmio.sc`, and new hook-only programs. `cat.sc` needs `cinclude(fcntl.h)` and `HOSTED`.
20. **Ownership of shared runtime pieces** (resolved in the reconcile): M6 creates `libsc_platform.a`, `libsc_mem.a`, `safec_gc.h`, `safec_math.h` and the initial `safec_thread.h`; M9.0 completes `safec_thread.h` as ABI-1; M8 implements GC, math, `posix` and `c11` and edits those headers only in single dedicated tasks (a02, a13, b03, c01).
