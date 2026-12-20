# Proposal: Reconciling `--require=proved` with `prelude/laws.sc` Axioms

Status: **Adopted and implemented (M7, 2026-12-20)**
Target phase: **M7 (`proofs` & `judge` — Tier 4, pick up first in M7, order #12)** — establish `by axiom` and `--require=proved` vs `--require=proved-strict` before writing M7's `prelude/laws.sc` proof tests.
Amends: `spec/rules.md` §B.2, §B.9, §C.6, §G.4.5, §D.3; `spec/modules-and-tooling.md` §5.

---

## 1. Problem

Three rules in `spec/rules.md` combine to make `--require=proved` practically unusable for 32-bit and 64-bit integer programs:

1. **Zero built-in arithmetic in the proof core (`rules.md` §C.3):** The definitional equality normalizer has no built-in algebraic rules (`x + 0 == x`, `a + b == b + a`, etc.). All integer identities live in `prelude/laws.sc`.
2. **Large-width prelude laws are `by assume` (`rules.md` §B.9):** While `u8`/`i8`/`u16`/`i16` identities can be discharged `by test(all())`, 32-bit and 64-bit integer laws exceed exhaustive testing limits and are recorded in `prelude/laws.sc` as `by assume(...)` (or `by test(sample(...))`).
3. **Transitive assumption level propagation (`rules.md` §C.6, §G.4.5):** Any theorem `T` that invokes a prelude law `L` inherits `L`'s assumption set (`proved assuming: L`), and the effective discharge level of `T` is the minimum of `T` and all assumptions in its set.

**Result:** A user theorem over `u32`, `u64`, `i32`, `i64`, `usize`, or `isize` that rewrites by *any* prelude arithmetic law—even `u64_add_zero`—is classified as `assumed` (or `tested`), and **fails `--require=proved`**. Thus `--require=proved` cannot accept almost any realistic systems proof.

---

## 2. Design Options

### Option A: Prove 32/64-bit Prelude Laws Structurally in `prelude/laws.sc`
Represent machine integers inductively or via bit-vectors inside the core and prove `u32`/`u64` ring laws in `prelude/laws.sc` using `by proof`.
- **Pros:** Zero axioms in the TCB for arithmetic; pure foundational soundness.
- **Cons:** Requires bit-vector induction principles in the core language and large generated proof terms; slows down `safec --judge` and complicates the C99-to-core correspondence.

### Option B: Distinct `trusted_prelude` Axiom Tier — **Recommended**
Distinguish **audited toolchain axioms** (declared exclusively in compiler-provided `prelude/laws.sc`, hashed into every `.sci` and verified by `safec --judge`) from **user assumptions** (`by assume("...")` in user/library code):

1. Introduce a dedicated discharge level in the lattice:
   $$\text{proved} \;>\; \text{proved\_with\_prelude} \;>\; \text{tested} \;=\; \text{runtime} \;>\; \text{assumed}$$
   —or equivalently, keep the four user-facing `--require` levels (`proved`, `tested`, `runtime`, `assumed`), where:
   - **`by axiom("...")`** is a prelude-only discharge form (E116 outside compiler-provided `prelude/laws.sc`), audited and pinned by the toolchain's `prelude/laws.sc` SHA-256 hash.
   - **`--require=proved`** accepts obligations whose assumption set contains **only** `prelude/laws.sc` `by axiom` entries (zero user `by assume`, zero `by test`, zero unverified `termination of f`).
   - **`--require=proved-strict`** (or `--no-prelude-axioms`) demands a literally empty assumption set (zero axioms even from `prelude/laws.sc`), for users who want pure foundational proofs.
2. Every build report and `safec --judge` summary still prints the **exact** set of prelude axioms used and the `prelude/laws.sc` hash—nothing is hidden.

### Option C: Built-In Bit-Vector Decision Procedure in Core / `judge`
Add an algebraic/linear-arithmetic decision procedure to C.3.
- **Pros:** Solves both axiom trust and manual `rewrite` ergonomics.
- **Cons:** Violates SafeC's explicit Design Rule of keeping `safec --judge` under ~2,000 LOC with no SMT solver.

---

## 3. Proposed Specification Changes

### 3.1 `spec/rules.md` §B.2 & §B.9
- Add `by axiom("reason")` as a discharge form permitted **only** in compiler-provided `prelude/laws.sc` (using it in any other unit is **E116**, matching intrinsic declarations).
- Update `compiler/tools/gen_laws.sh` / `prelude/laws.sc` so non-exhaustively-testable machine-integer identities (`u32`, `i32`, `u64`, `i64`, `usize`, `isize`) use `by axiom("C99 two's-complement/wrapping arithmetic")` instead of `by assume`.
- Exhaustively testable small-width laws (`u8`, `i8`, `bool`, `u16`) may remain `by test(all())` or `by proof` (and `u8`/`i8` bit-identities remain `by axiom` if needed for uniformity under `--require=proved`).

### 3.2 `spec/rules.md` §C.6 & §G.4.5
- Define an obligation's status cleanly:
  - **`proved`**: proved by kernel with empty assumption set.
  - **`proved (prelude axioms: ...)`**: proved by kernel; every entry in its transitive assumption set is a `prelude/laws.sc` `by axiom`.
  - **`tested` / `runtime` / `assumed`**: contains at least one `by test`, `by assume`, or unverified `termination of f` obligation.
- `--require=proved` accepts `proved` and `proved (prelude axioms: ...)`, and rejects `tested`, `runtime`, and `assumed`.
- Add `--require=proved-strict` to accept *only* `proved` (empty assumption set).

### 3.3 `spec/rules.md` §D.3 (`safec --judge`)
- `judge` already verifies the `prelude/laws.sc` SHA-256 hash across all units. Update `judge` to distinguish `axiom` entries from `assume` entries and enforce `--require=proved` vs `--require=proved-strict` identically to `safec`.

---

## 4. Examples

```safec
// User code:
theorem add_zero_u64(x: u64) -> eq(u64, x + 0, x) {
    return u64_add_zero(x); // from prelude/laws.sc (`by axiom`)
}
```
- **Before:** `safec check --require=proved` **fails** because `u64_add_zero` is `by assume`.
- **After:** `safec check --require=proved` **succeeds**, reporting `add_zero_u64: proved (prelude axioms: u64_add_zero [prelude/laws.sc sha256:...])`. `safec check --require=proved-strict` still rejects it if the user wants zero axioms.

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Strictly relaxes a broken gate (`--require=proved`) while preserving full auditability via the reported axiom list and `--require=proved-strict`.
- **Open Question:** Should `u8`/`i8` prelude laws discharged `by test(all())` also count as `proved` under `--require=proved` (since exhaustive testing over a finite domain of 256 values *is* a finite proof by case analysis)? Recommendation: yes—`by test(all())` on a finite domain with pure body is mathematically equivalent to exhaustive case splitting, and can be accepted under `--require=proved` (while remaining distinct under `--require=proved-strict`).
