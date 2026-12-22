# Plan: SafeC-Implemented Syntax Library (`libsafec_syntax`) and Dynamic Embedded VM (`std/vm`)

**Status:** Proposed implementation plan
**Related:** `spec/proposals/std-vm.md`, `spec/language.md` §2–§3, `spec/grammar.md`, `spec/dyn.md`, `compiler/docs/architecture.md`, `compiler/src/syntax/`

---

## 1. Objective

Build a **second, SafeC-implemented lexer + parser library (`libsafec_syntax`)** that compiles to a linkable library (both a native SafeC module and a C-ABI static/shared library) and serves **three consumers through one generic API**:

1. **Main `safec` compiler (`compiler/src/syntax/`)** — full SafeC grammar, diagnostics, error recovery, `parse_file`, `parse_buffer`.
2. **Compile-time interpreter & macro system (`compiler/src/ct/`)** — `parse_tokens` across all 18 `ParseCat` categories, `$splice` tokens (`ParseOpts.splices`), `NK_TOKTREE`, `OriginId` provenance, `ast_splice_clone`, and `ast_splice_subst`.
3. **Dynamic-only embedded VM (`std/vm` / `libsafec_vm`)** — runtime scripting engine per `spec/proposals/std-vm.md`, parsing dynamic SafeC scripts with strict resource bounds and zero dependency on compiler internals (HIR/Sema/process-aborting allocators).

The migration uses a **copy-out + strangle** approach: copy the current C11 `compiler/src/syntax/` files into a standalone library tree, lock down a byte-exact **differential oracle test rig** against the existing compiler frontend, and replace C files with SafeC one file at a time while keeping the oracle green at every commit.

---

## 2. Architectural Principles

1. **One grammar, one lexer, one parser.** Avoid maintaining a separate toy parser for `std/vm` (superseding the "separate small parser" assumption in `spec/proposals/std-vm.md` §8). Profile restrictions (e.g., rejecting `unsafe`, `extern`, `comptime`, generics in `std/vm` v1) are enforced via `ScSyntaxProfile` flags and/or the VM's AST-to-bytecode compiler with exact source spans.
2. **Host-agnostic boundary (`ScSyntaxHost`).** `libsafec_syntax` never calls `abort()`, `xmalloc()`, `fprintf(stderr, ...)`, or compiler-private `Arena`/`Interner`/`SrcMap`/`Diags` directly. All allocation, string interning, source lookup, and diagnostic emission flow through a small `ScSyntaxHost` vtable (with built-in default implementations for standalone/VM callers).
3. **Flat, index-based data model.** Tokens, AST nodes, child lists, and origins live in flat contiguous arrays indexed by `u32` handles (`TokId`, `NodeId`, `OriginId`, `SymId`).
   - SafeC code uses `Vec(ScNode)` / `Vec(u32)` with zero recursive pointer ownership or `unsafe` pointer graphs.
   - The C ABI exposes the exact same flat structs (`ScSyntaxResult`), plus a thin compatibility adapter (`ast_bridge.c`) so `compiler/src/sema/` and `compiler/src/ct/` keep working unchanged during incremental cutover.
4. **Bounded by construction.** Every lexer/parser entry point accepts `ScSyntaxLimits` (`max_source_bytes`, `max_tokens`, `max_nodes`, `max_depth`, `max_errors`). Compiler callers pass generous defaults; `std/vm` passes host-configured `Limits` and converts limit breaches into `VmErr` cleanly.
5. **No bootstrap deadlock.** Stage-0 `safec` (C11) compiles `libs/syntax/` SafeC sources. Optional checked-in generated C99 snapshots (or a two-stage `make` target) guarantee clean builds on machines without a prebuilt `safec`.

---

## 3. Repository Layout

```text
libs/
  syntax/
    include/
      safec_syntax.h          # Stable C99 ABI header (host vtable, flat Token/Node, parse API)
    c_src/                    # Copied from compiler/src/syntax/ (shrunk to 0 as .sc files replace them)
      bridge/
        ast_bridge.c          # Adapter between flat ScAst and legacy compiler Ast/Node* during cutover
        host_default.c        # Default standalone ScSyntaxHost (heap/pool, interner, diag buffer)
    sc_src/                   # SafeC implementation (grows 1-for-1 as c_src/*.c files are retired)
      mod.sc                  # Public SafeC API (also exports extern "C" symbols for safec_syntax.h)
      tok.sc                  # TokKind, Kw, Punct, Token, kw_lookup, punct_name
      ast.sc                  # NodeKind, Aux enums, NF_* flags, flat Node/NodeList/Origin tables
      lit.sc                  # Literal decoding helpers
      lex_num.sc              # Integer, float, duration lexing
      lex_str.sc              # String, raw string, char escape lexing
      lexer.sc                # Main lexer state machine + limits
      parse_core.sc           # Parser state, cursor, depth/error limits, ParseCat dispatch
      parse_recover.sc        # Synchronization & error recovery
      parse_type.sc           # Type syntax
      parse_pat.sc            # Pattern syntax
      parse_expr.sc           # Primary, unary, binary, postfix, args, array, closure, if, select
      parse_stmt.sc           # Blocks, statements, loops
      parse_item.sc           # Items, contracts, requirements, imports, ct/when
      splice.sc               # ast_splice_clone, ast_splice_subst, OriginId provenance
      dump.sc                 # tok_dump, ast_dump (oracle-compatible formatting)
    tools/
      syntax_oracle.c         # Differential harness: C reference vs libsafec_syntax
    Makefile / mk fragment

compiler/
  std/
    vm.sc                     # Public safe SafeC API (Vm, Module, VmErr, Limits)
    vm/
      compile.sc              # Flat ScAst -> verified stack bytecode + v1 profile validator
      bytecode.sc             # Opcodes, constant pool, line table, chunk layout
      verify.sc               # Stack-balance, jump-target, local/const bounds verifier
      exec.sc                 # Stack VM over std/dyn.Dyn (frames, fuel, cancellation, traps)
      host.sc                 # Host callback registry & dispatch
  runtime/
    include/safec_vm.h        # Stable C host ABI (ScVm, ScVmModule, ScVmErr, ScVmHostFn)
    vm/vm_abi.c               # Minimal C shim: handles, ScDyn/GC rooting, C callback trampolines
```

---

## 4. Generic API Surface (`safec_syntax.h` & SafeC `syntax`)

### 4.1 Host Vtable & Limits

```c
typedef uint32_t ScSym;      /* 0 = none */
typedef uint32_t ScFileId;
typedef uint32_t ScNodeId;   /* 0 = none */
typedef uint32_t ScOriginId; /* 0 = source */

typedef struct ScSyntaxLimits {
    uint32_t max_source_bytes; /* 0 = unlimited */
    uint32_t max_tokens;       /* 0 = unlimited */
    uint32_t max_nodes;        /* 0 = unlimited */
    uint32_t max_depth;        /* 0 = default (256) */
    uint32_t max_errors;       /* 0 = default (50) */
} ScSyntaxLimits;

typedef struct ScSyntaxHost {
    void *ctx;
    void *(*alloc)(void *ctx, size_t size, size_t align);
    void *(*realloc)(void *ctx, void *ptr, size_t old_sz, size_t new_sz);
    void  (*free)(void *ctx, void *ptr, size_t sz);

    ScSym (*intern)(void *ctx, const char *s, size_t n);
    const char *(*sym_text)(void *ctx, ScSym sym, size_t *out_len);

    const char *(*file_text)(void *ctx, ScFileId file, size_t *out_len);
    void (*diag)(void *ctx, uint8_t sev, uint32_t code,
                 ScFileId file, uint32_t lo, uint32_t hi,
                 const char *msg, size_t msg_len);
} ScSyntaxHost;
```

### 4.2 Profile, Options, and Entry Points

```c
typedef enum ScSyntaxProfile {
    SC_PROFILE_FULL       = 0, /* Main compiler: full SafeC grammar */
    SC_PROFILE_DYN_SCRIPT = 1, /* std/vm: implicit dynamic mode, script profile checks */
    SC_PROFILE_CT_TOKENS  = 2, /* CT/macro parse_tokens: category-directed, optional splices */
} ScSyntaxProfile;

typedef struct ScParseOpts {
    uint8_t  profile;          /* ScSyntaxProfile */
    bool     compiler_unit;    /* intrinsic decls allowed */
    bool     eager_branches;   /* parse `when` branches eagerly */
    bool     dynamic;          /* dynamic mode (pragma(dynamic) or script) */
    bool     splices;          /* allow $name NK_SPLICE */
    ScSyntaxLimits limits;
} ScParseOpts;

/* Lexer & Parser entry points */
int      sc_syntax_lex(ScSyntax *syn, ScFileId file, const ScSyntaxLimits *lim, ScTokSlice *out, uint32_t *nerr);
ScNodeId sc_syntax_parse_file(ScSyntax *syn, ScFileId file, const ScParseOpts *opts);
ScNodeId sc_syntax_parse_buffer(ScSyntax *syn, const char *path, const char *text, size_t len, const ScParseOpts *opts);
ScNodeId sc_syntax_parse_tokens(ScSyntax *syn, const ScToken *toks, uint32_t ntoks,
                                ScParseCat cat, ScOriginId org, const ScParseOpts *opts);

/* CT / Interpreter / Macro helpers */
ScOriginId sc_syntax_origin_new(ScSyntax *syn, ScSpan quote, ScSpan call, ScOriginId parent, ScSym macro);
ScNodeId   sc_syntax_splice_clone(ScSyntax *syn, ScNodeId root, ScOriginId org);
ScNodeId   sc_syntax_splice_subst(ScSyntax *syn, ScNodeId tmpl, ScOriginId org,
                                  const ScSpliceBind *binds, size_t nbinds);

/* Flat AST read-only accessors (zero-copy for both C and SafeC) */
const ScNode   *sc_syntax_node(const ScSyntax *syn, ScNodeId id);
const ScNodeId *sc_syntax_list(const ScSyntax *syn, ScListRef ref, uint32_t *out_len);
const ScToken  *sc_syntax_toks(const ScSyntax *syn, ScTokSlice ref, uint32_t *out_len);
```

### 4.3 How Each Consumer Uses It

| Consumer | `ScSyntaxHost` wiring | `ScParseOpts` | AST consumption |
|---|---|---|---|
| **Main compiler (`safec`)** | `Arena` + `Interner` + `SrcMap` + `Diags` | `SC_PROFILE_FULL` | Reads flat `ScNode` (via `ast_bridge.c` during migration, directly after cutover) |
| **CT / Macros (`src/ct/`)** | Shares compiler's `ScSyntax` | `SC_PROFILE_CT_TOKENS`, `splices=true/false`, `ParseCat` | `sc_syntax_parse_tokens`, `sc_syntax_splice_subst`, `OriginId` |
| **Embedded VM (`std/vm`)** | Bounded VM pool + local interner + `VmErr` sink | `SC_PROFILE_DYN_SCRIPT`, `dynamic=true`, host `Limits` | SafeC `vm/compile.sc` walks `ScNode` directly by `NodeId` to emit bytecode |

---

## 5. Phased Implementation Plan

### Phase 0 — Copy-Out & Standalone Build (C Baseline)
- **Tasks:**
  1. Copy `compiler/src/syntax/*.{c,h}` into `libs/syntax/c_src/`.
  2. Define `libs/syntax/include/safec_syntax.h` and implement `host_default.c` and `ast_bridge.c`.
  3. Add `compiler/mk/syntax_lib.mk` (or `libs/syntax/Makefile`) to build `build/libsafec_syntax.a` without touching `compiler/src/syntax/`.
- **Exit criterion:** `libsafec_syntax.a` builds cleanly with `-std=c11 -Wall -Wextra -Wpedantic -Werror` under ASan/UBSan.

### Phase 1 — Differential Oracle Test Rig
- **Tasks:**
  1. Build `tools/syntax_oracle` linking both the existing `libcomp.a` frontend (`compiler/src/syntax/`) and `libsafec_syntax.a`.
  2. For every `.sc` file in `compiler/tests/`, `compiler/std/`, `compiler/prelude/`, `examples/`, `book/examples/`, and `ext-tests/`:
     - Compare `tok_dump` output byte-for-byte.
     - Compare `ast_dump --ids --spans` output byte-for-byte.
     - Compare diagnostic NDJSON (`code`, `severity`, `file`, `line`, `col`, count).
  3. Add unit oracle tests for all 18 `ParseCat` values in `parse_tokens`, `splices=true/false`, `OriginId`, `ast_splice_clone`, `ast_splice_subst`, and `ScSyntaxLimits` overflow/depth rejection.
  4. Wire `make -C compiler test-syntax-oracle`.
- **Exit criterion:** 100% pass rate (0 diffs) across the entire corpus with the C baseline.

### Phase 2 — Incremental C -> SafeC Replacement (Lexer & Tables)
Replace one C file at a time with its SafeC equivalent compiled via `safec --emit-lib=static` (linking `c_src` + `sc_src` objects into `libsafec_syntax.a`), running `make test-syntax-oracle` after **every single file**:

1. **Wave 2a (Tables & Utilities):** `kw.c` -> `kw.sc`, `ast_names.c` -> `ast_names.sc`, `lit.c` -> `lit.sc`, `origin.c` -> `origin.sc`, `tok_dump.c` -> `tok_dump.sc`.
2. **Wave 2b (Lexer):** `lex_num.c` -> `lex_num.sc`, `lex_str.c` -> `lex_str.sc`, `lexer.c` -> `lexer.sc`.
- **Exit criterion:** Entire lexer is 100% SafeC; token oracle + lexical error oracle (`E100`–`E103`, `E110`, `E112`, `E115`) pass with 0 diffs under ASan/UBSan.

### Phase 3 — Incremental C -> SafeC Replacement (AST & Parser)
Continue one-file-at-a-time replacement from leaf parsers to top-level driver, keeping the oracle green at every step:

1. **Wave 3a (AST core & CT splicing):** `ast.c`, `ast_walk.c`, `ast_dump.c`, `splice_subst.c`.
2. **Wave 3b (Leaf parsers):** `parse_recover.c`, `parse_targ.c`, `parse_args.c`, `parse_array.c`, `parse_type.c`, `parse_pat.c`.
3. **Wave 3c (Expression & Statement parsers):** `parse_primary.c`, `parse_unary.c`, `parse_bin.c`, `parse_if.c`, `parse_loop.c`, `parse_block.c`, `parse_stmt.c`, `parse_closure.c`, `parse_select.c`.
4. **Wave 3d (Item & Top-Level parsers):** `parse_contract.c`, `parse_req.c`, `parse_ct.c`, `parse_import.c`, `parse_item.c`, `parse_core.c`.
- **Exit criterion:** Zero C parser/lexer files remain in `libs/syntax/c_src/` (only thin C ABI host/bridge shims). Full oracle passes 100% on `{gcc, clang} × {debug+san, -O2}`.

### Phase 4 — Main Compiler Cutover
- **Tasks:**
  1. Add `USE_SAFEC_SYNTAX=1` build option in `compiler/` linking `libsafec_syntax.a` through `ast_bridge.c` (and later directly to flat `ScNode` once desired).
  2. Run full `sh compiler/ci.sh` (`test-unit`, `test-conf`, `test-cli`, `hdrcheck`, `qcheck`, `book/verify.sh`, `ext-tests/run.sh`).
  3. Verify Stage-1 (`safec` built with C syntax) and Stage-2 (`safec` built with SafeC syntax) produce identical `.sci`, `.c`, and test outputs.
  4. Decide bootstrap strategy: commit generated C99 snapshot of `libsafec_syntax` in `libs/syntax/bootstrap/` (regenerated by a script like `gen_ints.sh`) so `make -C compiler` stays zero-dependency C11.

### Phase 5 — Dynamic Embedded VM (`std/vm`) on `libsafec_syntax`
Implement `spec/proposals/std-vm.md` using `libsafec_syntax` as its frontend:

1. **Stage 5a — Bytecode Compiler & Verifier (`compiler/std/vm/{bytecode,compile,verify}.sc`):**
   - Calls `libsafec_syntax` in `SC_PROFILE_DYN_SCRIPT` mode with `Limits` mapped to `ScSyntaxLimits`.
   - Walks flat `ScNode`s; rejects unsupported v1 static constructs (`unsafe`, `extern`, `cinclude`, `include`, `comptime`, `theorem`, generics, user structs/enums, concurrency) with `VmErr.Compile` + exact `file:line:col`.
   - Lowers supported dynamic profile (`fn`, `const`/`var`, `if`/`else`, `while`, `for x in`, `break`/`continue`/`return`, literals, `list[...]`/`map{...}`, indexing, `Dyn` ops/methods, `host.name(...)`) to stack bytecode.
   - Verifies opcodes, constant/local/fn bounds, jump targets, and stack-height balance (`VmErr.Verify`).
2. **Stage 5b — Stack VM & Resource Enforcement (`compiler/std/vm/{exec,host}.sc`):**
   - Executes bytecode over `std/dyn.Dyn` values (shared libsafec GC heap).
   - Enforces fuel (`max_steps`), `max_call_depth`, `max_value_depth`, `max_heap_bytes`, and cooperative host cancellation/deadline hooks.
   - Contains all script traps (divide by zero, OOB index, bad arity, type mismatch, explicit `trap`) as `VmErr.Trap` — never `abort()`.
3. **Stage 5c — SafeC Facade & C Host ABI (`compiler/std/vm.sc`, `safec_vm.h`, `vm_abi.c`):**
   - Safe SafeC API (`Vm`, `Module`, `VmErr`, `Limits`, `load_source`, `load_file`, `register_host`, `call`, `call_main`).
   - Narrow C99 ABI shim (`safec_vm.h` + `vm_abi.c`) exposing `ScVm`, `ScVmModule`, `ScVmHostFn` over the stable 16-byte `ScDyn` layout.
   - Supersedes stub registry in `compiler/runtime/dyn/scd_vm.c`.
4. **Stage 5d — Parity Corpus & `safec run` / REPL:**
   - Shared conformance tests verifying identical output/error semantics between AOT `pragma(dynamic)` units and `std/vm` scripts for the v1 profile.
   - Wire `safec run FILE.sc` and REPL as thin frontends over `libsafec_vm`.

---

## 6. Key Risks & Mitigations

| Risk | Mitigation |
|---|---|
| **C/SafeC ABI mismatch during hybrid phase** | Keep `safec_syntax.h` structs strictly `extern "C"` POD with explicit fixed-width fields (`u8`/`u16`/`u32`/`u64`) and static size/offset assertions (`_Static_assert`). |
| **OOM / trap inside SafeC parser aborting VM host** | Use fallible allocation through `ScSyntaxHost.alloc` + explicit `ScSyntaxLimits` checks before `Vec` growth; never let parser hit `sc_trap` on untrusted input. |
| **Bootstrap circularity** | Keep `compiler/src/syntax/` untouched until Phase 4; ship generated C99 bootstrap snapshot for `libsafec_syntax` so `cc` alone can always build `safec`. |
| **Parser error-recovery drift** | Oracle checks `err_*` tests (including exact error count, codes, and line/col) after every single file replaced. |
| **VM performance in SafeC** | Pre-size `Vec`s, keep bytecode dispatch tight with integer opcodes and flat operand stack; benchmark hot loops and keep `ScVm` ABI stable if any inner loop later needs tuning. |
