# Proposal: Per-Function Integer Overflow Mode (`pragma(overflow(wrap))`)

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/language.md` §7.4 (integer arithmetic & overflow), §11 (pragmas), `compiler/src/sema/pragma.c`, `compiler/src/sir/build_expr.c`, `compiler/src/lower/chelp_arith.c`.
Motivation: Craft traps on signed and unsigned integer overflow by default — the right safe default for general application code. However, bit-level kernels such as cryptographic hashes (SHA-1, SHA-256, SipHash, FNV-1a), PRNGs (xorshift, PCG), checksums, and fast-math bit hacks (`fast_exp`) intentionally rely on two's-complement wraparound on nearly every operation. Writing `.wrapping_add(...)` / `.wrapping_mul(...)` dozens of times per function hurts readability. A lexical `pragma(overflow(wrap))` opt-in lets these kernels use ordinary `+`, `-`, `*` operators cleanly and auditably.

---

## 1. Syntax

Item-level pragma attached to a function or method (same placement rules as `pragma(inline)`):

```craft
pragma(overflow(wrap))
fn sha1_round(a: u32, f: u32, e: u32, k: u32, w: u32) -> u32 {
    return rotl32(a, 5) + f + e + k + w;
}

pragma(overflow(wrap))
fn fast_exp(x: f32) -> f32 {
    const bits: u32 = (((x * 12102203.1615614) as i32) + 1065353216) as u32;
    return f32.from_bits(bits);
}
```

Supported modes:
- `pragma(overflow(trap))` — default Craft behavior (traps on overflow).
- `pragma(overflow(wrap))` — two's-complement modular wraparound on integer overflow.
- *(Future extension: `pragma(overflow(saturate))` for DSP/audio/graphics clamping.)*

---

## 2. Semantics

1. **Affected operators inside the annotated function body**:
   - Integer `+`, `-`, `*`, unary `-`, and compound assignments `+=`, `-=`, `*=` lower to wrapping arithmetic (identical semantics to `.wrapping_add`, `.wrapping_sub`, `.wrapping_mul`, `.wrapping_neg`).
   - Signed integer wrapping is **well-defined two's-complement** (never C signed-overflow UB: lowering casts to the corresponding unsigned type, performs the op, and casts back, matching `wrapping_*`).
2. **Unaffected operations (still trap!)**:
   - **Division and remainder by zero** (`a / 0`, `a % 0`) ALWAYS trap.
   - **Slice/array bounds checks** ALWAYS remain active.
   - **Shift counts >= bit width** continue to trap (or require explicit `.wrapping_shl` / `.wrapping_shr`) so accidental bad shifts aren't hidden.
   - **Integer narrowing casts (`as`)** retain their existing semantics.
3. **Lexical scope only (no dynamic propagation)**:
   - `pragma(overflow(wrap))` applies **only** to operators lexically inside that function's body.
   - Calling another function `foo()` from inside a `pragma(overflow(wrap))` function does **not** change `foo()`'s overflow mode.
   - Generic instantiations preserve the overflow mode of the generic function's own definition.
4. **Interaction with `comptime` and Proofs**:
   - `comptime` evaluation of a `pragma(overflow(wrap))` function uses wrapping arithmetic deterministically.
   - Proof obligations for overflow (`no_overflow`) are not emitted for wrapping operators inside `pragma(overflow(wrap))`; all other contracts/refinements/bounds obligations remain unchanged.
5. **Safety & Auditability**:
   - `pragma(overflow(wrap))` is **100% safe** (two's-complement wrapping is memory-safe and deterministic, with zero UB).
   - It does not grant `unsafe` and is explicitly visible at the function declaration for code review and `rules` auditing (e.g., a project rule can forbid or require review of `overflow(wrap)` if desired).

---

## 3. Implementation Touchpoints

1. **Sema (`sema/pragma.c`, `sema/hir.h`)**:
   - Recognize `overflow(wrap)` and `overflow(trap)` in `pragma_item`, setting a flag bit (`DF_OVERFLOW_WRAP`) on `HirDef`.
2. **SIR (`sir/build_expr.c`, `sir/build_assign.c`)**:
   - When lowering `HX_BIN` / `HX_UN` / compound assign inside a function with `DF_OVERFLOW_WRAP`, emit the existing wrapping SIR ops (`SIR_BIN_WADD`, `SIR_BIN_WSUB`, `SIR_BIN_WMUL`, `SIR_UN_WNEG`) instead of the trapping ops.
3. **CT Interpreter (`ct/interp_expr.c`)**:
   - Check `cx->fn->flags & DF_OVERFLOW_WRAP` when evaluating integer `+`/`-`/`*` so compile-time evaluation matches runtime behavior.
4. **C Lowering**: Zero changes needed — wrapping SIR ops already exist and emit UB-free C99 unsigned arithmetic.
