# PRD: the native slice — compile and run real programs through C lowering

Milestone: **vertical slice** (spans M0–M6 assets out of stage order)
Status: planned
Depends on: M0b/M0c (base, driver), M1 (front end), M2b/M2c (resolver, modules, interfaces), M3 (typer), M6a (targets, layout, cc driver), M6b (writer, mangler, literals, helpers)

## Problem

Today nothing lowers a program to C. `safec compile hello.sc` writes only
`hello.sci`; `safec build` prints `not implemented`; there is no `src/sir/`.
The M6 plan gates its emitter (M6c) behind M5e (SIR + borrow checking) and
M4d (generics), so the whole toolchain cannot execute a single program until
three more milestones land.

That is the wrong order for finding bugs. Nearly all the value of SIR and
borrow checking is in *diagnosing* programs that would otherwise compile, and
we cannot currently run any program at all. Porting C-level test programs now
would exercise the lexer, parser, resolver, typer, layout model, name
mangling, helper emitters and the C driver against real code weeks earlier
than the milestone order allows.

## Goal

A SafeC program that is semantically C-like — C-level types plus SafeC's
declaration syntax, `const`/`var`, `if`, `while`, `for`, `match`, integer and
float arithmetic, arrays, structs, function calls, `include` — compiles to C
and runs, produced by the native C compiler.

Concretely, all three must work from a cold checkout:

```
safec build examples/hello.sc -o hello && ./hello
safec build examples/fizzbuzz.sc -o fizz && ./fizz
safec build examples/printf_demo.sc -o pdemo && ./pdemo
```

and a `safec run` that builds into a temp dir and executes.

## Non-goals (explicitly deferred)

- **Borrow checking.** No loan, move, drop or region diagnosis. Reads and
  writes type-check; a program that would be rejected by M5 compiles and may
  misbehave at run time. `unsafe` is accepted and ignored. This is the price
  of running programs now, and it is recorded in every emitted file's header.
- **Generics and monomorphisation** (M4d). A generic item is a compile error
  `E600-slice: generics are not lowered yet`, not silent misbehaviour.
- **SIR.** The slice lowers typed HIR directly to C. When M5 lands, SIR
  becomes the input of a second backend; the slice's emitter is then the
  reference implementation and the differential oracle (see
  `docs/design/backends.md`).
- **Trait dispatch beyond the built-in requirement table.** `satisfy` items
  are ignored; comparisons on aggregates fall to `E505`.
- Closures that capture, `?`/`or` beyond what M3d already rewrites, `own`/`gc`
  allocation semantics beyond what `libsafec` can stub, dynamic files,
  concurrency, proofs, `test`, `safec test`.
- **Full `cinclude`.** See Requirement 5 — a deliberate subset.

## Requirements

1. **A view over typed HIR.** `src/lower/view.h` (`lv_*`) — the read-only
   accessors the emitter needs: unit items in order, a function's params,
   result, body; statements and expressions by kind; the type of every
   expression; a def's name, kind, flags, unit; scalar literals' values. No
   new analysis: everything comes from the typed HIR that `safec check`
   already produces.

2. **Type spelling.** `src/lower/ctype.c`: `Type*` → C type (`lv_ctype`),
   for primitives, `ptr`, `ref`/`mut` (as `T*`), `own`/`gc` (as `T*` for the
   slice), arrays, slices (`{T *p; usize n;}`), tuples and structs/unions,
   enums (tag + payload union), `str` (`{const char *p; usize n;}`),
   function pointers, and `void`. Every spelling must agree with
   `layout_type`, and `cw_layout_chk` assertions are emitted so a mismatch is
   a compile error in the generated C, not silent corruption.

3. **Expression and statement emission.** `src/lower/emit_expr.c`,
   `emit_stmt.c`: literals through `cconst.h`; locals and defs through the
   mangler; unary/binary through `chelp_*` where an operation can trap
   (division, remainder, shifts, float→int, narrowing casts, checked index),
   plain C where it provably cannot; assignment, `if`/`while`/`for`,
   `match` (as a labelled `if`/`switch` chain — no SIR needed), `return`,
   `break`/`continue` with labels, blocks with tail expressions, calls,
   struct literals, tuple fields, array literals, indexing and range views.
   Every emitted statement carries `#line` back to the SafeC source.

4. **Function and item emission.** `src/lower/emit_fn.c`, `emit_item.c`:
   prototypes from declarations (so call order does not matter), definitions
   from bodies, `extern "C"` declarations as C prototypes, top-level
   `const`/`var` as C globals with static initialisers from the constant
   evaluator, struct/union/enum definitions from layout, and `main` as
   `int main(void)` calling the SafeC `main` and returning its `i32`.

5. **`cinclude` subset: emit `#include`, translate only for SafeC's own
   typing.** `cinclude` is lowered in two halves, and only one of them
   produces C text.

   **a. To the C compiler: a real `#include`.** `cinclude("stdio.h")` and
   `use c = cinclude(stdio.h)` add `#include <stdio.h>` to the unit's
   `CW_INCLUDES` section through `cw_include` (which already dedupes and keeps
   first-insertion order). The C compiler sees the *real* declarations, so
   types, struct layouts, `enum` values and the calling convention are correct
   by construction and cannot drift from our idea of them. We do **not**
   re-emit translated prototypes into C: that would duplicate declarations
   and, for anything with a tag type, risk two incompatible `struct FILE`
   definitions. Emitting the include is also the only way a `FILE *` obtained
   from one header stays compatible with a function declared in another.

   **b. To SafeC's checker: a declaration table, not a parser.** The slice
   does **not** write a C declaration parser. The specification already
   mandates the artefact needed: `prelude/c99.sc` (Q73, **C99 library table**)
   holds "one SafeC foreign declaration for each function that C99 clause 7
   declares in a standard header, with the name of that header", and is
   "exactly what `cinclude` produces for the C99 standard headers, written out
   once". The slice ships the subset of that table its whitelisted headers
   need (`printf`, `puts`, `putchar`, `FILE`, `size_t`, `int8_t`..`uint64_t`,
   `malloc`, `free`, `memcpy`, `strlen`, `sqrt`, ...) using the §13.2 mapping
   (`c_int`, `usize`, `ptr const c_char`, `<stdint.h>` types), and `cinclude`
   resolves a name by looking it up there and recording which header to
   include. M2f then replaces that hand-written subset with the generated full
   table plus the real preprocessor and translator (its `f01`-`f11`:
   `cinc_pp.c`, `cdecl_*.c`, `cmap_*`, `cmacro.c`) and the slice's entries are
   deleted rather than maintained.

   **Why the split is permanent, not a slice shortcut.** The specification
   requires it. §13.3 **Declaration sources** (Q65): the output `#include`s
   the header "in the same form (`<file>` for the bare form, `"file"` for the
   quoted form) and in the same order as the `cinclude` calls, before any
   generated declaration. The compiler emits no prototype of its own for the
   name", and structs, enums and typedefs are "not re-emitted either". Source 2
   extends the same rule to the C99 library: include the one standard header,
   emit no prototype. Only *source 3* - a name no header and no standard table
   declares - gets a generated C prototype. So the C backend never re-emits a
   `cinclude`d declaration. What M2f adds is the **input** side: run the C99
   preprocessor with the same `-I`/`-D`/`-U` and predefined macros as the build
   compiler (Q67), translate every declaration by the §13.2/§13.3 mapping,
   translate object-like macros per Q67, and check a hand-written declaration
   against the header (E402). None of that changes what is emitted.

   **What a later backend does.** LLVM and any other backend consume the same
   foreign declarations (source 1/2 names arrive as opaque `HirDef`s carrying
   `DF_CINCLUDE` and their exact C names) and must reach the C symbol with the
   C ABI; they do not re-translate headers. The split is therefore permanent for
   *every* backend, not only the C one.

   **c. Object-like macros.** `#define`s such as `EOF`, `CHAR_BIT` or
   `SEEK_SET` are not declarations, so (b) skips them by default. For the
   whitelist the slice asks the configured C preprocessor once per header
   (`cc -E -dM header`, the same probe machinery `ccprobe.c` already uses) and
   admits the macros whose replacement list is an integer or a string literal
   as SafeC `const`; anything with parameters or a non-literal body is
   skipped. Asking the compiler beats parsing `#if` chains, and it keeps the
   admitted values exactly what the C compiler will use.

   **d. The whitelist** (`stdio.h`, `stdlib.h`, `string.h`, `math.h`,
   `stdint.h`, `stdbool.h`, `stddef.h`, `limits.h`, `ctype.h`) bounds (b) and
   (c), not (a): any header may be included into the C, but a header the
   translator cannot handle yields SafeC-visible declarations only for what it
   did translate, and anything it could not parse is skipped with a note
   recorded in the emitted C, never a hard error. `cinclude` of a header
   outside the whitelist is `E600-slice: cinclude of this header is not
   supported yet`, so an unhandled header fails loudly at the SafeC level while
   the whitelisted ones degrade gracefully.

   Consequence for `printf`: the call is checked against the translated
   `int printf(const char *, ...)`, and the emitted C is
   `printf(sc_cstr(s), sc_cstr(arg0), ...)` — each SafeC `str` argument is
   converted at the call site because the real prototype expects
   `const char *`. See requirement 9.

6. **A runtime.** `compiler/runtime/`: `safec_trap.h` (declarations only —
   `chelp_*.c` already emit calls to it), `safec_rt.c` implementing the trap
   hooks (message + exit), `sc_program_init`, `sc_alloc`/`sc_free` backed by
   `malloc`/`free`, `sc_str` helpers for `str` literals, and bounds-check
   helpers used by checked indexing. `libsafec.a` is built by the Makefile
   and linked by `safec build`.

7. **Driver.** `safec build FILE.sc -o OUT` and `safec run FILE.sc [args]`:
   resolve → type-check → (`cinclude` translation) → emit C into the build
   dir (or a temp dir for `run`) → `cc -c` each unit → link with
   `libsafec.a` → report the C compiler's diagnostics mapped back through
   `#line`, with the SafeC exit convention (0 ok, 1 SafeC diagnostic, 2
   input error, and the program's own status for `run`). `--emit-c` keeps
   the generated C; `--keep-c` implies it.

8. **`include` and multi-unit programs.** `include("math.sc")` with `pub`
   functions is emitted as one C translation unit per SafeC unit, then
   linked, using the existing `.sci` interfaces for signatures and the
   mangler for symbol names. This reuses M2c unchanged; no interface change.

9. **A printf demonstration.** `compiler/std/io.sc` (or `libsafec`'s C side)
   provides enough for `printf`:
   ```safec
   fn main() -> i32 {
       c := cinclude(stdio.h);
       c.printf("hello, %s: %d\n", "safec", 42);
       return 0;
   }
   ```
   Varargs through a foreign declaration must work: this is the acceptance
   test for requirement 5 and the foreign-call path.

10. **The gate.** `make test` runs a new `tests/native/` area: each `ok_`
    case is compiled by `safec build`, executed, and its stdout compared to
    `expected.txt`. Plus `ci.sh` exercising gcc and clang. The four
    `examples/` programs above must pass. Nothing in `tests/native/` may use
    a feature the slice excludes.

## Interfaces

```c
/* src/lower/emit.h — the slice's entry point */
typedef struct EmitOut {
    Sb *c_text;      /* the generated C for one unit */
    uint32_t nerr;   /* failures that are ours, not the C compiler's */
} EmitOut;

bool lv_emit_unit(EmitCtx *ctx, const HirUnit *u, EmitOut *out);
/* Reads the typed HIR of one unit; appends C to out->c_text.
   Returns false only for an unsupported construct, which is reported
   as E600-slice naming it. */

typedef struct EmitCtx {
    Arena *arena;
    TyCtx *tctx;
    const LayoutModel *model;
    const TargetCfg *tcfg;
    Cw *w;                 /* the M6b writer, one per unit */
    Mangler *mg;
    struct { const char *header; const char *cdecls; } cincs[32];
    uint32_t ncincs;
} EmitCtx;
```

The emitter sits behind the `Backend` interface from
`docs/design/backends.md`, so SIR's backend is a second implementation, not a
rewrite.

## Tasks

Stage **N0 — prove the pipe (smallest possible)**

| id | task |
|---|---|
| n01 | `compiler/runtime/safec_trap.h` + `safec_rt.c` + Makefile `libsafec.a` |
| n02 | `src/lower/view.h` and `view.c` over typed HIR; unit tests |
| n03 | `src/lower/ctype.c`: Type → C spelling, with `cw_layout_chk` assertions |
| n04 | `emit_expr.c`/`emit_stmt.c`: int literals, locals, `+ - * /`, `return`, `fn` bodies, calls |
| n05 | `emit_item.c`: fn prototypes/definitions, `main` wrapper |
| n06 | driver `safec build` (emit → `cc -c` → link `libsafec.a`), `--emit-c`, `--keep-c` |
| n07 | `tests/native/` area + `run.sh` mode; `examples/hello.sc` |

Gate for N0: `safec build examples/hello.sc -o hello && ./hello` exits 0 having printed nothing, and `tests/native` has one passing case.

Stage **N1 — C-level types and control flow**

| id | task |
|---|---|
| n10 | `ctype`: arrays, structs, unions, enums, pointers, function pointers, `str`; layout assertions for each |
| n11 | struct/union/enum definitions and struct literals, field and tuple-field access |
| n12 | `if`/`else`, `while`, `for` (both forms), `break`/`continue` with labels, blocks with tails |
| n13 | `match` over integers, bools, chars and enums, with `_`/`default` |
| n14 | checked arithmetic through `chelp_*` (div, rem, shifts, casts, f2i) and checked indexing |
| n15 | top-level `const`/`var`, and a test per type class |
| n16 | `safec run` |

Gate for N1: fizzbuzz using `match`, `for`, struct counters, integer division and a `str` field.

Stage **N2 — foreign calls, headers, printf**

| id | task |
|---|---|
| n20 | `extern "C"` declarations emitted as C prototypes; varargs support |
| n21 | `compiler/std/c99.sc` (or `prelude/c99.sc`): the hand-written subset of the Q73 C99 library table for the nine whitelisted headers; `cinclude` resolves names through it |
| n22 | `cinclude`/`use c = cinclude(...)` wired through M2c's resolver: table lookup for the SafeC-visible declarations, `cw_include` for the emitted `#include`, qualified-only visibility (Q86) |
| n23 | `cinclude(stdio.h)` → `printf`; `examples/printf_demo.sc` |
| n24 | `str` as `{const char*, usize}` with literal and `cinclude` interop |
| n25 | `tests/native` cases per included header (a call through each of the nine), plus an `E600-slice` case for an unwhitelisted header |

Gate for N2: the printf demo prints `hello, safec: 42` and exits 0, on gcc and clang.

Stage **N3 — multi-unit and hardening**

| id | task |
|---|---|
| n30 | `include` across units: one C translation unit per SafeC unit, linked |
| n31 | two-unit example and a `tests/native/two_unit` case |
| n32 | diagnostics from `cc` mapped back through `#line` to SafeC positions |
| n33 | `ci.sh` covers the native area; `--emit-c` goldens so emitted C is reviewed |
| n34 | documentation: `compiler/docs/native.md` — what the slice supports, what it rejects, and the E600-slice list |

Gate for N3: `ci.sh` green on gcc/clang × debug/opt with the native area enabled; `examples/` all build and run.

## Risks

- **Type spelling drift.** Mitigated by emitting `sc_layout_chk_*` assertions from
  the same `LayoutModel` the emitter uses, so a mismatch fails the C compile.
- **Silent semantic divergence without borrow checking.** A program that moves
  twice or aliases a `mut` will compile and can corrupt memory. Mitigated by
  running the native area and the ported programs under ASan/UBSan in `ci.sh`,
  and by documenting that the slice is a testing vehicle, not a supported
  configuration.
- **`cinclude` translation breadth.** The declaration-only parser will meet
  headers it cannot parse. Requirement 5 makes that a skip, not a failure, so
  the slice degrades instead of breaking.
- **Replacement cost when M5 lands.** The emitter is behind the `Backend`
  interface and reads typed HIR only, so it becomes the reference backend and
  the differential oracle rather than dead code.

## Decisions

1. **`own`/`gc` go through `sc_alloc`/`sc_free`** — not bare `malloc`, not
   leaked `T*`. `box`/`box_zeroed` lower to `sc_alloc(sizeof(T))` (zeroed for
   the `*_zeroed` forms), `free`/`unbox`/`drop` to `sc_free`. The runtime
   keeps a size header and poison-on-free, so a double free or use-after-free
   of a boxed value fails deterministically under the slice instead of
   silently working. Without drops a program that leaks still just leaks —
   which is honest, because M5 will report the missing *drop*, not the missing
   `free`. (`own(T)` is spelled `T*` in C either way; the difference is which
   allocator the value came from and that `sc_free` can detect misuse.)

2. **`str` is fat: `sc_str { const char *ptr; size_t len; }`**, matching
   `layout_type`/`LayoutTypeOps` exactly. String literals become `sc_str`
   constants in the data section. A foreign call expecting `const char *`
   converts at the call site with **`sc_cstr(s)`**, which returns `s.ptr` and,
   in a debug build, checks `ptr[len] == '\0'` so a non-terminated slice is
   caught instead of silently over-read. Values *returned* from C as
   `const char *` are wrapped with **`sc_str_from_c`**, which computes the
   length at the FFI boundary.

3. **`printf` varargs:** each SafeC `str` argument at a variadic foreign call
   is converted with `sc_cstr`; integer arguments are cast to the promoted C
   type the prototype implies (`%d` reads an `int`, whatever the SafeC width),
   and the emitter inserts that cast rather than relying on default
   promotions. The same rule applies to the format-string argument.
