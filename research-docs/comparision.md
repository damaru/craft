# Language Feature Comparison: C, Rust, Zig, Marvin, and Craft

Date: 2026-12-04. Non-normative reference comparing Craft (`spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, `spec/type-inference.md`, `spec/dyn.md`, `spec/concurrency.md`, `spec/generics.md`, `spec/errors.md`, `spec/control-flow.md`, `spec/memory.md`, `spec/modules-and-tooling.md`) against C99, Rust, Zig, and Marvin (`research-docs/marvin.md`).

| Feature | C (C99) | Rust | Zig | Marvin | Craft |
|---|---|---|---|---|---|
| **Target / lowering** | Native (via compiler) | Native (LLVM/Cranelift) | Native (self-hosted/LLVM) | Static x86-64 Linux binary | Strictly-conforming C99 |
| **Memory model** | Manual `malloc`/`free` | Ownership + NLL borrow checker | Explicit allocators (manual) | Bump arenas (`mark`/`release`), no `free` | `own(T)` + NLL borrow checker + borrow-checked `Arena` + `Rc`/`Arc` + optional `gc(T)` |
| **Drop / destructors** | None | RAII `Drop` + drop flags | `defer` / `errdefer` | None (bulk arena release) | Scope-end drops for `own(T)` + block-scoped `defer` / `defer (e)`, no hidden drop flags |
| **Garbage collection** | None | None (library `Rc`/`Arc`) | None | None | Optional `gc(T)` (`Copy`, no `^g` in safe code) |
| **Integer overflow** | Signed UB, unsigned wraps | Debug traps, release wraps | Traps in safe modes (`+%` wraps) | Wraps (all widths) | Wraps (all 8 widths, two's-complement C99) |
| **Implicit conversions** | Many (usual arithmetic) | None | Widening only | None | None (in static mode) |
| **Default float literal** | `double` (`f64`) | Inferred, else `f64` | `comptime_float` | `f32` | `f64` |
| **Type inference** | None | Local bidirectional | Local (`const x = e`) | Local (`:=`) | Step-4 HM on obligation engine (locals + private `fn`) |
| **Null safety** | Nullable raw pointers | `Option<T>` | Optional `?T` | Tagged `enum` | Non-null borrows/owners; nullable `ptr(T)` in `unsafe` |
| **Bounds checking** | None | Always on (unsafe bypass) | On in safe modes | Always on (stops w/ `file:line`) | On by default (`--f-disable-boundscheck`) |
| **Error handling** | Return codes / `errno` | `Result<T, E>` + `?` | Error unions `!T` + `try` | Tagged `enum`, no `?` sugar | `Result(T, E)` (`T or E`), `?`, `expr or fallback`, tuple returns, `requires` traps |
| **Tagged unions / `match`** | Manual `struct` + `union` | `enum` + exhaustive `match` | `union(enum)` + `switch` | `enum` + `match` | `enum` with payloads + exhaustive `match` (OR, ranges, guards, destructuring) |
| **Methods** | None | `impl` blocks | Declarations inside `struct` | None (`x.f(a)` -> `f(x, a)` UFCS) | `fn Type.name(self: &/^/T)` sugar, no `impl` blocks |
| **Closures** | None | `Fn`/`FnMut`/`FnOnce` | None (struct + fn ptr) | None (nested `fn` captures nothing) | Stack `ref`/`mut` closures + heap `own`/`gc` closures |
| **Generics** | Preprocessor / `_Generic` | Monomorphised + trait bounds | `comptime` type params | Monomorphised `[T]`, no bounds | Unified `T: type` / `a: lifetime` generic structs, enums, functions, methods; private HM monomorphisation |
| **Traits / interfaces** | None | Traits + `dyn Trait` | None (comptime duck typing) | None | `requirement` / `satisfy` + operator requirements + fat-pointer `dyn_ref`/`dyn_own` |
| **Metaprogramming** | Textual `#define` | Declarative + proc macros | `comptime` execution | `-D` flags, minimal | Typed `fn @` compile-time interpreter + `when` + `quote` |
| **Proofs & contracts** | `assert` (runtime) | External tools (Kani/Prusti) | `assert` (runtime) | `test` blocks | Built-in `law`, `requires`/`ensures`, `by proof`/`test`/`assume`, independent `judge` |
| **Dynamic / scripting mode** | None | None | None | None | `Dyn` (`libsafec`) + per-file `pragma(dynamic);` (`spec/dyn.md`) |
| **C FFI** | Native | `extern "C"` + `unsafe` | `@cImport` + `extern` | C interop in `DETAILS.md` | `extern "C"` + `cinclude` + C-ABI structs by value |
| **Concurrency** | `pthreads` / C11 threads | `Send`/`Sync` + threads | OS threads / async | Single-threaded | Lexical structured concurrency (`scope`/`start`/`spawn`), `Send`/`Sync`, `Mutex`/`RwLock`/`Atomic`/`Channel` |
| **Diagnostics** | Compiler-dependent | Rich codes + suggestions | Good, no stable codes | Stable codes (`E0301`), `--json`, `explain` | All errors per run, `E0xx`–`E5xx` ranges, `--json` NDJSON, `#line` C99 debugging |