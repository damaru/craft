# Backend boundary and alternative backends

Status: design note. Applies from M6 onward. Related plans:
`docs/plans/compiler-m6-emit-build.md` (the C emitter), `docs/plans/compiler-m5-sir-borrowck.md`
(SIR), `docs/plans/safec-compiler.md` (pipeline).

## 1. Question

Can `safec` later emit LLVM IR, or machine code/assembly, instead of C? And what must be decided
now so that neither becomes a rewrite?

## 2. Where the boundary already is

The pipeline is

```
AST (M1) -> HIR resolved names (M2) -> typed HIR (M3/M4) -> SIR (M5) -> C (M6) -> cc -> binary
```

SIR is a CFG of basic blocks over places and operands with explicit storage, drop, `defer`, loan and
trap/divergence semantics. By the time M6 sees it, it is **elaborated**: static drops are resolved,
there are no run-time drop flags, and loans are compile-time facts that never reach code generation.
A code generator therefore needs only: types and layout, places and operands, calls (with their
calling convention), control flow terminators, static drop points, traps, and constants.

That is a conventional, backend-friendly shape. It is also deliberately free of C-specific
decisions: monomorphisation, drop glue and helper emission are M6's, described in the M6 plan's
decisions D1-D5, not SIR's.

## 3. Rule: the emitter sits behind a backend interface

M6 must not let "print C" leak into the driver, the pipeline or the test harness. The shape is:

```c
typedef struct Backend {
    const char *name;                                   /* "c", later "llvm", "asm" */
    int  (*prepare)(Sema *, HirUnit *, LowerOut *);      /* optional per-unit work */
    int  (*emit_unit)(Sema *, HirUnit *, FILE *);        /* one translation unit */
    int  (*emit_meta)(Sema *, HirUnit *, FILE *);        /* config, exports, side files */
} Backend;
```

- the C backend is `backend_c.c` (today's `src/lower/`); it is the **reference implementation**;
- the driver selects a backend from `--emit=` and the existing option/Stage tables, so adding a
  backend is a row, not a driver rewrite;
- `LowerOut` stays backend-neutral: it is the in-memory unit (types, instances, helpers, diagnostics)
  that any backend can read;
- the three-pass unit driver and `--stop-after` are untouched: a backend never changes semantics,
  only the spelling of the program.

This is a rule, not an optimisation: it costs one vtable and one option row now, and saves a
restructure later.

## 4. Option A: SIR -> LLVM IR

### What it takes

- **Types and layout.** Map SIR types to LLVM types through the *one* layout model
  (`layout.h`/`layout_ops.h`, `TargetCfg`), never a second table. Aggregates, tuples, enums with
  payloads, slices, `str`, arrays, function-pointer types.
- **Places and moves.** Places become addresses; `alloca` for locals, SSA values for operands;
  moves are `memcpy`/load-store per the layout model; zero-initialisation policy stays a emitter
  decision, not a language rule (M6 D1).
- **Calls and the ABI.** This is the real work. The language promises C interop (`extern "C"`,
  `cinclude`, transparent foreign aggregates, `ptr const`, the C99 library table), so the LLVM
  backend must reproduce the *same* C ABI the C backend does: by-value aggregate passing, return
  conventions for structs, `bool` as `_Bool`, `char` as `uint32_t`, unions as `unions`, alignment
  and packing pragmas. LLVM's target data layout plus a C-ABI-conformant lowering gets there, but
  the result must match the C backend's observable behaviour, not merely compile.
- **Drops, defers, traps.** Already static in SIR; lower to calls into libsafec (`sc_trap*`), same
  as the C backend, so the runtime story is shared.
- **Constants.** The M6 rules stay: hex float literals, `INFINITY`/`NAN` bit patterns, designated
  initialisers for aggregates, `static const` for top-level `const`. LLVM has direct equivalents
  (`0x...`, `APFloat`, constant structs).
- **Debug info and `#line`.** `#line` is a C-source feature; with LLVM the equivalent is DWARF
  debug locations for every SIR origin (the same mapping Requirement 12 asks for, in a different
  encoding). Decide early whether `--no-line-directives` maps to "no debug locations".
- **Names.** The mangler (§6.8, `sc_...`) is backend-neutral and must be shared. `--demangle` keeps
  working for both backends because encodings are shared, not re-invented.
- **Sanitizers.** ASan/UBSan coverage is currently through the C compiler. An LLVM backend needs
  `-fsanitize` equivalents at IR level or a fallback to instrumented C for the sanitizer test runs.

### What it buys

- Better optimisation at `-O2`/`-O3` than a C compiler can generally do from generated C.
- LTO across units, and a route to targets without a usable C toolchain.
- Precise diagnostics/debug info and coverage.

### What it costs

- An LLVM/Clang dependency in the build and release story (size, versioning, bitcode
  compatibility), which matters for a compiler that otherwise needs only a C99 compiler.
- ABI drift risk: any mismatch with the C backend is a silent interoperability bug. The mitigation
  is a differential test suite (§6).
- Two code paths for every emitter rule (helpers, traps, name mangling, constants), unless they are
  factored into shared modules before the second backend exists.

## 5. Option B: SIR -> machine code / assembly

SIR is still high level: places, aggregates, calls, no virtual registers, no allocation decisions.
Going straight from SIR to assembly means building, per target:

- instruction selection for every type and operator (including the checked arithmetic of §4 and
  the `as` conversion table);
- register allocation and spilling;
- the calling conventions and ABI of every supported platform (the same C ABI problem as Option A,
  but now implemented by hand);
- stack layout, prologue/epilogue, varargs, `setjmp`/`longjmp` interplay (Requirement 39 of M6);
- position-independent code, dynamic linking, relocations, symbol visibility, unwinding;
- debug info emission.

That is a full backend (the scope of LLVM or Cranelift), not a milestone task. The economical shape
is an intermediate level:

```
SIR -> MIR (machine-level: virtual registers, explicit loads/stores, target ops) -> asm/object
```

`MIR` is also where a register allocator and an instruction selector can be tested independently,
and where a second target is added by a table rather than a rewrite.

Direct SIR -> asm without a MIR layer is only defensible for a single, small, freestanding target
(bare metal, no unwinding, no dynamic linking) where the language's C-ABI promises are explicitly
not made. It is not a general-purpose backend plan.

## 6. Invariants that keep the choice open

These hold regardless of which backend exists:

1. **One layout model.** `TargetCfg` + `layout_type` are the only source of sizes, alignments and
   ABI decisions. A second backend reads them; it never re-derives them.
2. **One mangler.** Names (`sc_...`, helper `sc_H...`, generic `G...E`) come from one module shared
   by every backend.
3. **One runtime.** Traps, checks, panic and the libsafec boundary stay calls with fixed names, so
   every backend links the same runtime.
4. **Backend-neutral `LowerOut`.** The in-memory lowered unit is what post-lowering checks (M8's
   E214) and the build report read; a backend only renders it.
5. **Semantics are tested, not text.** Conformance and borrow tests assert behaviour; only the C
   emitter has byte-level golden tests, and those live in `tests/emit/` and are explicitly
   C-backend tests.
6. **Determinism.** Whatever the backend, output must be byte-identical across runs and relocated
   trees (M6 Requirement 10's spirit): no timestamps, no absolute paths, sorted tables.
7. **No backend in the front end.** Nothing above SIR may learn about C, LLVM or registers. The
   `CfgKV` configuration hash already exists to carry backend keys (compiler identity, flags) so the
   hash does not fork.

## 7. Recommended order

1. **Now (M6):** implement the C backend as today, but behind `Backend` and selected by `--emit=c`.
   Factor the shared pieces it will need anyway: mangler, layout, constants, traps.
2. **Differential harness:** make it possible to run the conformance suite against any backend
   (`SAFEC_BACKEND`/`--emit`). This is cheap while there is one backend and is the only way a
   second one can be trusted.
3. **Later:** SIR -> LLVM for `--emit=llvm`, kept optional (the C backend remains the bootstrap and
   default). Add it after M6 is stable, not during M6.
4. **Only if a target requires it:** MIR + instruction selection + register allocation, starting
   with one freestanding target; not before the LLVM path exists and the ABI is already verified by
   differential tests.

## 8. Non-goals for this note

- Choosing the LLVM version or the linking model; that belongs to a future milestone plan.
- Any change to SIR. If SIR needs an addition for a backend (it should not), it is raised against
  M5's plan, not patched per backend.
- Changing what `safec` promises about C interop: the C ABI is a language feature, not a backend
  detail.

## 9. Consequences for the M6 plan

- The emitter is reached only through the backend interface; `--emit=c` is the default and the only
  shipped value in M6.
- The driver's option table carries `--emit` from the start, so a later backend is a row.
- `tests/emit/` goldens stay C-specific; semantic tests stay backend-agnostic.

## 10. The native slice: a C backend ahead of SIR

The C backend is being built **before** SIR exists, as a deliberate vertical slice
(`docs/plans/compiler-native-slice.md`). It lowers **typed HIR** to C and runs the result through the
native compiler. This has three consequences for the boundary above, and all three are intended to
survive into the full M6 backend.

### 10.1 It is a backend, not a shortcut

The slice's emitter reads typed HIR directly rather than SIR because SIR does not exist yet. It is
still "a backend": it consumes a lowered, resolved, typed representation and produces one translation
unit. Nothing above it learns about C — `view.h` is a read-only projection of typed HIR, `ctype.h`
spells Craft *types*, not C decisions made elsewhere. When M5 lands, the SIR backend (M6c proper)
becomes the reference emitter and the HIR slice becomes either a second backend or a differential
oracle: two independent lowerings of the same program, compared on behaviour.

The slice is therefore **additive**. It does not change SIR, does not change what `safec` promises
about C interop, and does not fork the mangler, the layout model or the runtime.

### 10.2 The shared pieces are exactly the M6b ones

The slice consumes, unchanged, everything M6a/M6b already established:

| Concern | Module | Used by the slice as |
|---|---|---|
| names | `mangle.c`, `cnames.c` | `sc_` symbol names, helper names, C keyword escaping |
| layout | `layout_*.c`, `TargetCfg` | sizes, alignments, enum tag width, slice/str shapes |
| constants | `cint.c`, `cfloat.c`, `cstr.c` | integer minima, `%a` floats, byte-exact strings |
| writing | `cwriter.c` | sections, `#line`, includes, `cw_once`, layout assertions |
| checks | `chelp_*.c` | wrapping arithmetic, division traps, shift and cast checks |
| compiler | `ccrun.c`, `ccprobe.c`, `ccflags.c`, `paths.c` | invoking and probing the C compiler |

That reuse is the strongest evidence the boundary is in the right place: the slice adds *lowering*
(`emit_*.c`) and *spelling* (`ctype.c`, `view.c`), and almost nothing else.

### 10.3 Emitted C is a debugging surface, not a contract

The slice emits C as a build artefact. Programs may rely on Craft semantics only; the C text is
allowed to change between versions. Concretely:

- golden tests of emitted C exist (`tests/native/golden/`) but they are **C-backend tests**, exactly
  as section 6 invariant 5 says;
- behaviour is tested by building and running programs, on gcc and clang, under ASan/UBSan;
- `--keep-c` exists so a human can read the C while porting an external program, not so a program can
  depend on it.

The one thing emitted C must keep stable is the **runtime boundary**: `sc_str`, `sc_alloc`/`sc_free`,
`sc_trap*` and the `safec_trap.h` enum. Those are a shared contract with libsafec, and M5's backend
must emit calls into the same names.

### 10.4 What the slice explicitly does not enforce

Because borrow checking is M5's, the slice compiles programs that use values after a move, alias `^`
and `&`, or drop out of order. That is a real semantic gap and it is **stated in the emitted file's
header** and in `docs/native.md` rather than hidden. Tests for the slice run the built programs under
ASan/UBSan precisely because the compiler is not catching these yet.

That is also why the slice is a good early test bed: it exercises the type system, the layout model
and the C ABI on real programs — the parts M5 will not change — while leaving the parts M5 will
define (moves, drops, loans) unimplemented rather than guessed at.
