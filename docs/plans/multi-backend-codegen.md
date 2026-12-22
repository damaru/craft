# Plan: Multi-Backend Codegen Architecture (Zig-Style `codegen/` API + Clang/LLVM Backend)

**Status:** Proposed implementation plan
**Related:** `docs/design/backends.md`, `compiler/src/sir/sir.h`, `compiler/src/lower/`, `compiler/src/driver/`, `refs/zig/src/codegen.zig`

---

## 1. Objective

Introduce a **generic, pluggable native-ready codegen backend architecture** modeled on `refs/zig/src/codegen/`, refactor the existing C99 emitter behind it as the reference backend (`c`), and add a second backend starting with **Clang/LLVM (`llvm` / `clang`)**.

Specifically:
1. Extract backend-neutral lowering infrastructure (monomorphisation, layout, mangling, constant pool, drop glue, vtables, SIR legalization) out of `compiler/src/lower/` into `compiler/src/codegen/shared/`.
2. Define a generic **`CodegenBackend` API** (`compiler/src/codegen/backend.h`) patterned after Zig's `codegen.zig` (`legalizeFeatures`, `wantsLiveness`, `generateFunction -> AnyMir`, `emitFunction`, `generateLazySymbol`) so both IR backends (`c`, `llvm`/`clang`) and future direct machine-code backends (`x86_64`, `aarch64`, `wasm`, `riscv64`) plug in without touching the driver, SIR, or Sema.
3. Ship the **Clang/LLVM backend** (`--backend=clang` / `--backend=llvm`), lowering SIR directly to LLVM IR (`.ll`) and compiling/optimizing/linking through `clang` (with zero mandatory `libLLVM` C++ link dependency in v1, and an optional in-process LLVM-C API path later).
4. Establish a **differential verification harness** running the conformance suite across `c` and `clang` backends and cross-backend ABI interop tests.

---

## 2. Current Gaps in `compiler/`

Today:
- `compiler/src/lower/lower_api.c` directly calls `emit_unit_lower(...)` — there is no backend registry or vtable.
- `LowerOut` (`compiler/src/lower/lower.h`), `UnitOut` (`compiler/src/driver/unit_pipe.h`), and `BuildArtifact` (`compiler/src/driver/build.h`) hardcode C-specific fields (`Cw *cw, *strict_cw`, `char *c_path, *strict_c_path`).
- `compiler/src/lower/` mixes **shared backend-neutral logic** (`layout_*.c`, `mangle.c`, `mono.c`, `consts.c`, `vtable.c`, `glue.c`, `restrict.c`) with **C-specific emission** (`cwriter.c`, `ctype*.c`, `emit_*.c`, `chelp_*.c`).
- Checked arithmetic, bounds checks, float-to-int traps, and shift checks are re-implemented in C helper macros (`chelp_*.c`) rather than legalized at the SIR level for backends that want them expanded.

---

## 3. Target Directory Layout (Modeled on `refs/zig/src/codegen/`)

```text
compiler/src/codegen/
  backend.h               # CodegenBackend vtable, AnyMir union, CodegenOpts, CodegenOut, registry
  backend.c               # Backend table lookup (--backend=c|clang|llvm|x86_64|...)
  legalize.h / legalize.c # Shared SIR legalization driven by backend SirLegalizeMask
  liveness.h / liveness.c # Shared SIR liveness/interval analysis (run iff backend->wants_liveness)
  abi.h / abi_*.c         # C ABI classification (SysV AMD64, AAPCS64, Win64) over LayoutModel
  obj.h / obj_*.c         # Backend-neutral ObjWriter / Reloc / Atom / DebugLine surface
  shared/                 # Factored from src/lower/ (unchanged semantics, single source of truth)
    layout_*.c            # TargetCfg + LayoutModel
    mangle.c / names.c    # Deterministic sc_* symbol names + demangler
    mono.c / mono_subst.c # Monomorphisation queue
    consts.c              # Backend-neutral constant evaluation & interned data
    vtable.c / glue.c     # Vtable & drop-glue descriptors
  c/                      # Reference C99 backend (moved/adapted from src/lower/emit_*.c)
    backend_c.c           # Implements CodegenBackend ("c")
    mir.h                 # C-backend MIR (per-function buffered CWriter fragments)
    ...
  llvm/                   # Clang/LLVM backend (starts here!)
    backend_llvm.c        # Implements CodegenBackend ("llvm", alias "clang")
    ll_writer.h / .c      # Deterministic LLVM IR text emitter + SSA value/block naming
    ll_type.c             # SirTy + LayoutModel -> LLVM IR type spelling
    ll_abi.c              # C ABI lowering (direct/sret/byval/coerced regs) using abi.h
    ll_fn.c               # SirBody -> LLVM IR function (alloca locals, CFG blocks, terminators)
    ll_expr.c             # Rvalues, places, projections, checked ops, casts, aggregates
    ll_intrin.c           # SafeC intrinsics & runtime calls (sc_trap*, sc_alloc*, atomics, SIMD)
    ll_const.c            # Global constants, hex floats, byte strings, vtables, drop glue
    ll_dbg.c              # DWARF !DILocation / !DISubprogram metadata from SirOrigin
    ll_clang.c            # Invoking `clang -c` (flags, target triple, FP contract, sanitizers)
  x86_64/                 # Future native backend (same CodegenBackend interface)
  aarch64/                # Future native backend (same CodegenBackend interface)
```

*(Note: Because `compiler/Makefile` collects `src/*/*.c` by wildcard into `libcomp.a` with `<dir>__<name>.o`, subdirectories under `src/codegen/` can either use flat `src/codegen_<name>/` directories — e.g. `src/codegen/`, `src/codegen_c/`, `src/codegen_llvm/` — to obey the existing single-level wildcard rule with **zero Makefile edits**! We will use `src/codegen/`, `src/codegen_c/`, `src/codegen_llvm/` to strictly honor `compiler/docs/architecture.md`.)*

---

## 4. Generic Backend API (`src/codegen/backend.h`)

Directly inspired by `refs/zig/src/codegen.zig`:

### 4.1 Legalization Feature Negotiation
Each backend declares which SIR operations it wants pre-lowered into simpler SIR primitives before `generate_fn`:

```c
typedef uint64_t SirLegalizeMask;
enum {
    SIR_LEG_CHECKED_ARITH   = 1ull << 0, /* Expand checked +/-/* into branch + TM_TRAP */
    SIR_LEG_DIV_ZERO_TRAP   = 1ull << 1, /* Expand / and % zero/MIN-1 traps */
    SIR_LEG_SHIFT_BOUNDS    = 1ull << 2, /* Expand shift >= width traps */
    SIR_LEG_F2I_TRAP        = 1ull << 3, /* Expand float-to-int NaN/range traps */
    SIR_LEG_INDEX_BOUNDS    = 1ull << 4, /* Expand PJ_INDEX (!PJF_UNCHECKED) -> sc_trap_bounds */
    SIR_LEG_AGG_MEMCPY      = 1ull << 5, /* Lower large aggregate copies to memcpy intrinsic */
    SIR_LEG_STRUCTURED_CFG  = 1ull << 6, /* Preserve SirRegion (C backend); flat CFG otherwise */
    SIR_LEG_ENUM_SWITCH     = 1ull << 7, /* Lower RV_DISCR + tag checks */
    SIR_LEG_SAT_ARITH       = 1ull << 8, /* Expand saturating int intrinsics */
    SIR_LEG_SIMD_SCALARIZE  = 1ull << 9, /* Scalarize SIMD ops on targets without vector ISA */
};
```
- **C backend** requests `SIR_LEG_STRUCTURED_CFG` (uses `chelp_*.c` or legalized traps).
- **LLVM/Clang backend** uses native LLVM intrinsics (`@llvm.sadd.with.overflow.*`, `@llvm.usub.sat.*`, vector ops) and requests `SIR_LEG_DIV_ZERO_TRAP | SIR_LEG_SHIFT_BOUNDS | SIR_LEG_F2I_TRAP | SIR_LEG_INDEX_BOUNDS`.
- **Future native backends (`x86_64`, `aarch64`)** request whichever ops their instruction selector does not handle directly, matching Zig's `legalizeFeatures`.

### 4.2 Tagged `AnyMir` and `CodegenBackend` Vtable

```c
typedef enum {
    BK_C = 0,
    BK_LLVM,        /* --backend=clang or --backend=llvm */
    BK_X86_64,      /* future native */
    BK_AARCH64,     /* future native */
    BK_WASM,        /* future native */
} BackendKind;

typedef enum {
    ART_C_SOURCE,   /* .c (+ optional .strict.c) -> needs cc -c */
    ART_LLVM_IR,    /* .ll (+ optional .strict.ll) -> needs clang -c */
    ART_ASM,        /* .s -> needs assembler */
    ART_OBJECT,     /* .o directly emitted by backend (native backends) */
} ArtifactKind;

typedef struct AnyMir {
    BackendKind kind;
    union {
        struct CMir    *c;
        struct LlvmMir *llvm;
        void           *native; /* per-arch Mir* */
    } u;
} AnyMir;

typedef struct CodegenArtifact {
    ArtifactKind kind;
    const char  *path;        /* emitted file path (.c, .ll, .o) */
    int          fp_mode;     /* FPM_STRICT / FPM_RELAXED (Q203 split) */
    const void  *in_memory;   /* optional buffer before flush */
    size_t       in_mem_len;
} CodegenArtifact;

typedef struct CodegenOut {
    CodegenArtifact *artifacts;
    size_t           nartifacts;
    struct Summary  *sum;
    const CExport   *exports;
    size_t           nexports;
} CodegenOut;

typedef struct CodegenBackend {
    BackendKind  kind;
    const char  *name;           /* "c", "llvm", "x86_64", ... */
    const char  *alias;          /* e.g. "clang" for "llvm" */
    ArtifactKind artifact_kind;

    bool            (*supports_target)(const TargetCfg *cfg);
    SirLegalizeMask (*legalize_features)(const TargetCfg *cfg);
    bool            (*wants_liveness)(const TargetCfg *cfg);

    /* Unit lifecycle */
    BackendUnit *(*unit_begin)(const CodegenOpts *o, const SirUnit *u, Arena *a, Diags *d);

    /* Per-function two-stage codegen (mirrors Zig generateFunction + emitFunction) */
    int  (*generate_fn)(BackendUnit *bu, const SirBody *body, const SirLiveness *live, AnyMir *out);
    int  (*emit_fn)(BackendUnit *bu, const SirBody *body, const AnyMir *mir, ObjWriter *w);
    void (*mir_free)(AnyMir *mir);

    /* Globals & lazy symbols (drop glue, vtables, string literals, trap thunks) */
    int  (*emit_global)(BackendUnit *bu, const CodegenGlobal *g, ObjWriter *w);
    int  (*emit_lazy_symbol)(BackendUnit *bu, const LazySym *sym, ObjWriter *w);

    /* Finalize unit & produce backend-neutral CodegenOut */
    int  (*unit_finish)(BackendUnit *bu, ObjWriter *w, CodegenOut *out);

    /* Turn artifact into .o (no-op for ART_OBJECT; runs cc/clang -c for C/LLVM) */
    int  (*compile_to_obj)(const BuildRunCtx *ctx, const CodegenArtifact *art, const char *obj_path);
} CodegenBackend;
```

### 4.3 Why This Interface Scales to Native Backends
- **Pure per-function `generate_fn` -> `AnyMir`**: Enables future multi-threaded per-function codegen without locking the output object writer.
- **Explicit `ObjWriter` with sections, atoms, symbols, relocations, and debug lines**:
  - `c` and `llvm` backends write text sections into `ObjWriter` and delegate object generation to `compile_to_obj`.
  - Native `x86_64`/`aarch64` backends write machine bytes + relocation records (`R_X86_64_PC32`, `R_AARCH64_CALL26`, etc.) into `ObjWriter`, which flushes directly to ELF/Mach-O/COFF `.o` files.
- **Shared `LayoutModel` + `AbiClassify` + `Mangler` + `libsafec.a`**: Every backend produces symbols with the exact same `sc_*` mangled names, identical struct/enum layouts, identical C calling convention, and identical runtime trap calls (`sc_trap*`). Units compiled by different backends can be linked together seamlessly.

---

## 5. Clang/LLVM Backend Design (`src/codegen_llvm/`)

### 5.1 Strategy: Textual LLVM IR (`.ll`) + `clang` Driver First
- **Emit deterministic LLVM IR (`.ll`)** matching the target's `target datalayout` and `target triple` (derived from `TargetCfg`).
- **Invoke `clang -c`** (probed via `ccprobe.c` verifying `CC_CLANG`, or explicit `--cc=clang`) to optimize and emit `.o`:
  - `-O0` (debug) / `-O2` (`--release`), `-fno-fast-math` + `#pragma`/LLVM `strictfp` or `contract` flags matching SafeC's Q72/Q203 FP model (`FILE.ll` + `FILE.strict.ll` when relaxed FP is active).
  - `-fsanitize=address,undefined` forwarded cleanly for sanitizer test runs.
  - DWARF debug info (`!DICompileUnit`, `!DISubprogram`, `!DILocation`) emitted from `SirOrigin` unless `--no-line-directives` is set.
- **Zero `libLLVM.so` dependency in v1**: `safec` stays a small, fast C11 binary with zero C++ dependencies. If in-process compilation speed or JIT is ever needed later, an optional `USE_LLVM_C=1` emitter can plug into the same `ll_*` lowering layer.

### 5.2 SIR -> LLVM IR Mapping

| SIR Construct | LLVM IR Lowering |
|---|---|
| `SirLocal` (`_0.._N`) | `alloca` in entry block with alignment from `LayoutModel` (`mem2reg` promotes to SSA in `clang`) |
| `ST_STORAGE_LIVE` / `ST_STORAGE_DEAD` | `@llvm.lifetime.start.p0` / `@llvm.lifetime.end.p0` |
| `SirPlace` (`PJ_FIELD`, `PJ_INDEX`, `PJ_DEREF`, `PJ_DOWNCAST`) | `getelementptr inbounds` / `load ptr` / byte-offset GEP via `LayoutModel` |
| `RV_BINARY` (checked int) | `@llvm.{s,u}{add,sub,mul}.with.overflow.iN` -> branch on overflow bit -> `call void @sc_trap_arith(...)` + `unreachable` |
| `RV_BINARY` (float) | `fadd`/`fsub`/`fmul`/`fdiv` (strict IEEE-754 by default; `contract` only in relaxed units) |
| `RV_CAST` | `trunc`, `sext`, `zext`, `bitcast`, `sitofp`, `uitofp`, `ptrtoint`, `inttoptr`; `f2i` legalized with NaN/range trap |
| `RV_AGG` / `RV_CLOSURE` | `insertvalue` or `alloca` + field stores + `memcpy` for large aggregates |
| `TM_GOTO` / `TM_SWITCH` / `TM_RETURN` / `TM_TRAP` | `br`, `switch`, `ret`, `call void @sc_trap*(...)` + `unreachable` |
| `TM_CALL` (`CL_FN`, `CL_INDIRECT`, `CL_INTRINSIC`) | `call` lowered through `abi.c` (direct regs, `sret`, `byval`, varargs) |
| `ST_DROP` / `ST_FREE` | Direct call to mangled drop glue / `sc_free` |
| `extern "C"` / `cinclude` | Declared with exact C ABI signature from `abi.c`; opaque `ptr` (LLVM 15+ opaque pointers, matching `clang 23`) |
| `setjmp` (`std/setjmp`) | `returns_twice` attribute + `volatile` stores on address-taken locals |
| `inline asm` | LLVM `call asm sideeffect ...` |

---

## 6. Phased Implementation Plan

### Phase 1 — Backend Abstraction & C Backend Refactor (Zero Functional Change)
- **Tasks:**
  1. Create `compiler/src/codegen/backend.h` and `backend.c` with `CodegenBackend`, `AnyMir`, `CodegenOut`, and registry.
  2. Add `--backend=c|clang|llvm` CLI flag to `options.h` / `options.c` (default `c`), and include `backend=<name>` in `iface_config_hash` (`CfgKV`).
  3. Generalize `UnitOut` (`unit_pipe.h`), `BuildArtifact` (`build.h`), and `build_run.c` from hardcoded `c_path` to `CodegenArtifact` + `backend->compile_to_obj(...)`.
  4. Wrap existing `compiler/src/lower/` as `src/codegen_c/backend_c.c` implementing `CodegenBackend`.
  5. Add `SAFEC_BACKEND` support to `compiler/tests/run.sh`.
- **Exit criterion:** Full `sh compiler/ci.sh` green with `--backend=c`; zero diff on `tests/emit/` goldens.

### Phase 2 — Shared Legalization, Liveness & C ABI Classifier
- **Tasks:**
  1. Implement `compiler/src/codegen/legalize.c` (SIR-to-SIR pass driven by `SirLegalizeMask`: div/rem zero traps, shift bounds, f2i traps, index bounds, saturating arith).
  2. Implement `compiler/src/codegen/liveness.c` (optional CFG liveness/live-range computation for native backends).
  3. Implement `compiler/src/codegen/abi.c` starting with SysV AMD64 (`x86_64-linux`) and AAPCS64 (`aarch64-linux`), tested with unit tests verifying struct/union/enum/slice/tuple classification against `clang` C ABI.
  4. Introduce `ObjWriter` (`src/codegen/obj.h`) supporting both text writers (`c`/`llvm`) and binary atom/reloc buffers (ready for native backends).
- **Exit criterion:** Unit tests for `legalize.c`, `liveness.c`, and `abi.c` pass under ASan/UBSan; C backend continues passing 100%.

### Phase 3 — Clang/LLVM Backend Core (`src/codegen_llvm/`)
- **Tasks:**
  1. Implement `ll_writer.c`, `ll_type.c`, `ll_const.c`, `ll_clang.c`.
  2. Implement `ll_fn.c`, `ll_expr.c`, `ll_abi.c`: scalars, locals, control flow (`if`/`while`/`for`/`match`), structs, tuples, arrays, slices, `str`, enums with payloads, pointers/references, calls, recursion, drops, defers, traps.
  3. Wire `backend_llvm.c` into `backend.c` under names `"llvm"` and `"clang"`.
  4. Add `compiler/tests/codegen_llvm/` golden/smoke tests and `clang -c` object verification.
- **Exit criterion:** Core language tests (`run`, `trap`, arithmetic, control flow, aggregates, drops, `examples/hello`, `examples/print`) build and pass with `--backend=clang`.

### Phase 4 — Full Feature Parity & C Interop on Clang/LLVM Backend
- **Tasks:**
  1. Implement `ll_intrin.c` (checked/wrapping/saturating int ops, bit ops, `mem`/`alloc`, atomics, `setjmp`, SIMD vectors, inline `asm`).
  2. Implement closures, `dyn` trait objects / vtables, generics/monomorphisation, `pragma(dynamic)` units, concurrency (`std/thread`, channels), and relaxed-FP split (`FILE.ll` + `FILE.strict.ll`).
  3. Implement DWARF debug info (`ll_dbg.c`) mapping `SirOrigin` -> `!DILocation`.
  4. Add **cross-backend ABI interop tests**: compile unit A with `--backend=c` and unit B with `--backend=clang`, link together, and verify struct/slice/enum/callback calls in both directions.
- **Exit criterion:** `sh compiler/tests/run.sh --backend=clang` achieves parity on all backend-agnostic conformance areas (including `trap_*`, `std/*`, `examples/*`, and `ext-tests/`) under both `-O0` and `-O2 --release`, plus ASan/UBSan.

### Phase 5 — Native Backend Readiness (First Prototype: `x86_64` or `aarch64`)
- **Tasks:**
  1. Validate the generic `CodegenBackend` + `ObjWriter` + `SirLegalizeMask` + `SirLiveness` surface by scaffolding a minimal `src/codegen_x86_64/` (or `aarch64`) backend (register allocator, instruction selector, ELF `.o` writer) covering integer/control-flow/call smoke tests.
  2. Confirm zero changes are required to `src/driver/`, `src/sir/`, or `src/sema/` when adding the third backend.

---

## 7. Key Risks & Mitigations

| Risk | Mitigation |
|---|---|
| **C ABI drift between `c` and `llvm` backends** | Centralize ABI classification in `src/codegen/abi.c` over `LayoutModel`, and gate CI on cross-backend link/call tests (C-compiled caller <-> Clang/LLVM-compiled callee for tricky structs, unions, `str`, slices, varargs). |
| **LLVM textual IR version drift across `clang` versions** | Target modern opaque-pointer LLVM IR (`ptr`), probe `clang --version` in `ccprobe.c`, and test against the installed `clang` in CI. |
| **FP contraction / NaN / `-0.0` semantics (Q72, Q203)** | Emit strict IEEE-754 LLVM IR by default, emit separate `.strict.ll` for relaxed units, and run the existing FP conformance tests on `--backend=clang`. |
| **Leaking C-specific assumptions into `CodegenBackend`** | Keep `CodegenOut` strictly artifact-based (`CodegenArtifact`) and forbid `#include "codegen_c/..."` from `src/driver/` and `src/codegen/`. |
| **Compilation speed regression** | Keep `--backend=c` as default until `--backend=clang` passes full CI parity; `generate_fn -> AnyMir` design leaves room for parallel per-function lowering. |
