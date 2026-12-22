# Craft Standard Library Module Specifications (`spec/lib/`)

One file per module of the catalogue in `spec/stdlib.md`. `spec/stdlib.md` stays the index (tiers and exclusions); each `spec/lib/<module>.md` is the API specification of one module.

## Normativity

- The language documents (`spec/language.md`, `spec/grammar.md`, `spec/borrow-checker.md`, `spec/rules.md`, `spec/generics.md`, `spec/errors.md`, `spec/memory.md`, `spec/concurrency.md`, `spec/dyn.md`, `spec/modules-and-tooling.md`, `spec/bindings.md`) take precedence over these files.
- Where a module file restates an anchored API, the anchoring language section stays normative and the module file adds the module-specific API; where the module file and its anchor differ, the anchor governs and the difference is a defect.

## File layout

Every module file uses these sections, in this order (a section with nothing to say states "None."):

1. **Header**: title `# std/<name>: <one-line purpose>`, then `Tier` (prelude, 1, 2 or compile-time, `spec/stdlib.md` §1; binding-backed items named), `Depends on` (other `std/*` modules), and `Replaces` (C99/POSIX facilities).
2. **Purpose and scope**: what the module is for and what it deliberately does not do.
3. **Import**: `use <name> = include(std/<name>.sc);` (the bare form, `language.md` §3.3), and what is in scope after it.
4. **Types**: each type with its declaration in `spec/grammar.md` syntax and its properties: `Copy`, `Zeroable`, `Drop`, owner or not, `Send`/`Sync`, variance, GC-carrying, C layout.
5. **Requirements**: the requirements the module declares (with laws), and the satisfactions it provides.
6. **Functions and methods**: every public operation as a Craft signature (`pub fn Type(T: type).name(self: ref(Type(T)), ...) -> R`), followed by its semantics, preconditions (`requires` where it is checkable), result, errors, traps, complexity, and whether it allocates.
7. **Errors**: the module's error types (they satisfy `Error`, `spec/errors.md` §3) and which compile-time diagnostics (E-codes of `language.md` §15.2) its misuse raises.
8. **Safety**: the `unsafe` surface, the invariants the safe API relies on, and any `unsafe satisfy`.
9. **C lowering and platform**: how the types lower to C99, which C99 library functions or `libcraft` bindings implement it, and behaviour on freestanding targets.
10. **Examples**: short Craft examples in `spec/grammar.md` syntax.

## Conventions

- **Syntax:** only `spec/grammar.md` forms: `fn Type(T: type).method(...)` methods, `where R(T)` constraints, `T or E` / `Result(T, E)`, `Option(T)`, postfix `?`, `ref(a, T)` / `mut(a, T)` / `&T` / `^T`, `[]T` / `^[]T` / `slice(a, T)` / `slice_mut(a, T)`, `str(a)`, `own(T)`, `gc(T)`, `[N]T`.
- **No overloading** (`language.md`): one name, one signature. Variants get distinct names (`sort`, `sort_by`).
- **Sizes and indices** are `usize`; C ABI integers are the distinct `c_*` types.
- **Fallible operations** return `Result(T, E)` with a module error type; a contract violation that safe code cannot rule out statically traps (`language.md` §14.4) and the trap is documented. `try_*` variants return `Result` instead of trapping where both are useful.
- **Allocation:** a function that allocates says so and states its out-of-memory behaviour (trap, or `try_*` returning an error, `language.md` §11.2).
- **Concurrency:** blocking operations state whether they are cancellation points (`spec/concurrency.md` §4).
- **Timeouts (uniform across modules).** A library function that bounds a wait takes `timeout_ms: u64` (milliseconds; `Option(u64)` for an optional setting), the same unit as the language's duration literals, `sleep`, `scope timeout` and `select timeout` (`language.md` §5). `std/time`'s `Duration` is never a timeout parameter; the explicit conversions (`Duration.from_ms`, `as_ms_ceil`) are in `time.md` §2. **Three rules:** (1) a timeout of `0` means poll and never means infinite; (2) no sentinel value, `u64::MAX` included, means "forever": waiting without a limit is a separate operation (`recv` and `recv_timeout`, `wait` and `wait_timeout`, `accept` and `accept_timeout`) and an optional setting says "none" as `None`; (3) the bridge from a `Duration` is `as_ms_ceil()`, which rounds up and saturates. Every module with timeout parameters (`os`, `process`, `net`, `sync`, `test`) states these rules where it declares them and points to `time.md` §2.
- **Kind enums are append-only.** A library enum of error or classification kinds that may grow is declared `pragma(non_exhaustive)` (`language.md` §3.1): `IoErrKind` (`rw.md`), `FmtErr` (`fmt.md`), `Utf8ErrKind` (`utf8.md`), `log.Level` (`log.md`), `DynErrKind` (`dyn.md`) and `ParseErrKind` (`num.md`), and future library kind enums. Outside the declaring unit a `match` on one needs a `default` arm (E322). Variants may be **added**, at the end; they are never renamed, removed or renumbered, because the numbering is part of the contract (`E.from_int`/`as`, `language.md` §4.3b).
- **`IoErr.os`.** The field holds the platform code's 32-bit pattern in an `i32`; `err.os as u32` recovers a Windows `DWORD` or `HRESULT`.
- **Error plumbing.** Every module's error type satisfies `Error` (`std/error`) in its own unit and carries only plain data (the exception, `CliErr`/`ErrObj`, owns a `String`). Only `std/errobj` (Tier 2, split from `std/error`) provides an `ErrFrom` satisfaction, the generic `ErrFrom(own(ErrObj), F) where Error(F)` (legal since the orphan rule peels `own` to the head `ErrObj`, `rules.md` H.3; identity `?` on `own(ErrObj)` never consults it); the orphan rule makes the others illegal, so applications write `ErrFrom(AppErr, X)` for each library error `X`, or store any `Error` value with `ErrObj.from_error`. All I/O modules (`std/rw`, `std/io`, `std/fs`, `std/os`, `std/process`, `std/net`) share the one error type `IoErr` of `std/rw` (classified by `IoErrKind`), so `?` composes across them without conversions; `std/net`'s `NetErr` (parsing, `resolve`) is the one exception and has the explicit `NetErr.to_io`. `AllocErr` (failed fallible allocation) is declared in `std/mem`.
- **Formatting destinations.** `std/fmt` formats into any `W` with `Writer(W)` (`std/rw`); there is no `FmtSink` or `IoSink`. `std/vec` and `std/str` write `Writer(Vec(u8))` and `Writer(String)` (an allocation failure is `IoErrKind.OutOfMemory`); `FmtErr.Sink(IoErr)` carries the writer's error. `std/rw` also holds `Reader`, `IoErr`/`IoErrKind`, `SliceReader` and `SliceWriter`.
- **Tiers and binding-backed items.** A module has exactly one tier: 1 (no allocator) or 2 (allocator); there is no Tier 3. An item that transitively calls a binding family (`sc_os_*`, `sc_fs_*`, `sc_net_*`, `sc_time_*`, `sc_proc_*`) or needs a target C-library capability (`c_setjmp`, `c_stdio`, ...) is **binding-backed**: the module file marks it in its header and in section 9, and the interface records the capabilities per function. Importing a module is never an error; using a binding-backed item whose binding or capability is not selected is E214 at the use.
- **Capabilities.** A module declares an optional item only `when (target.HAS_X)` where the binding is selected but lacks one capability; the constants `HAS_*` and `DEBUG` are declared in `std/target` (`target.md` §3), derived from the selected OS binding (`spec/bindings.md` §3, §1.4), the target file's C-library capabilities and the build mode. The C interface of every binding (thread, OS, GC, math, platform hooks) is `spec/bindings.md`; module files cite it in section 9 and do not restate it.
- **`std/assert` versus `std/test`.** `std/assert` (production code, trap) and `std/test` (test bodies, non-fatal recorded failures, per-test process isolation) have disjoint names (`assert*` versus `expect*`) so both can be included unqualified; see each file's section on the relationship.
- **Receivers of views and smart pointers.** A `Copy` borrowed view (`str`, `slice`, `CStr(a)`) takes `self` by value (an iterator advances through `^self`); an owner takes `ref`, `mut` or by-value `self` by what the operation means (`CString.as_ptr` takes `ref`, `CString.into_string` by value). A type that satisfies `Deref` (the guards `Ref`, `RefMut`, `MutexGuard`, `ReadGuard`, `WriteGuard`) declares no `self` methods (E321): its operations are qualified associated functions. `Rc(T)` and `Arc(T)` do **not** satisfy `Deref`: they keep `get`, `clone` and the rest as `self` methods and every read of the shared value is the visible `r.get()` (`rc.md` §Access); no file writes `*r`, `r.field` or relies on auto-deref for a reference-counted handle.
- **Prelude names are not redeclared.** `swap`, `replace`, `take`, `unbox`, `drop`, `free`, `box*`, `gc.*`, `Option`, `Result`, the prelude requirements, `trap`, `unreachable` and the task names (`Task`, `Cancelled`, `sleep`, `checkpoint`; `t.join()` and `t.cancel()` are methods of `Task`) belong to the prelude (`spec/stdlib.md` §1).

## Index

| Tier | Modules |
|---|---|
| 1 no allocator | [mem](mem.md), [atomic](atomic.md), [cell](cell.md), [utf8](utf8.md), [error](error.md), [rw](rw.md), [setjmp](setjmp.md) (capability `c_setjmp`), [slice](slice.md), [fmt](fmt.md), [math](math.md), [num](num.md), [hash](hash.md), [rand](rand.md), [assert](assert.md), [encoding](encoding.md), [time](time.md) (binding-backed clocks) |
| 2 allocator | [str](str.md), [vec](vec.md), [map](map.md), [errobj](errobj.md), [rc](rc.md), [arena](arena.md), [dyn](dyn.md), [json](json.md), [io](io.md), [sync](sync.md), [test](test.md), [fs](fs.md), [path](path.md), [os](os.md), [process](process.md), [net](net.md), [cli](cli.md), [log](log.md) (the I/O and OS modules have binding-backed items) |
| compile-time | [induct](induct.md), [meta](meta.md), [derive](derive.md), [target](target.md) |
