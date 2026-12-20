# Proposal: Content-Addressed Proof and `by test` Verification Cache

Status: **Adopted and implemented (2026-12-20)** — `--proof-cache` and `proof_cache.{h,c}` implemented (`test_proof_cache.c`).
Amends: `spec/rules.md` §B.2 (proof dependencies and testing), §D.3 (`judge` core file); `spec/modules-and-tooling.md` §5 (`.sci` interfaces, build options).
Source: Unison content-addressed pure test caching (`unison-lang.org/docs/the-big-idea/`), Bazel/Nix action caching.

---

## 1. Problem

Step 7 (proof checking, `judge`, and deterministic `by test(...)`) is the most compute-intensive phase of a SafeC build:
- `by test(all())` evaluates up to 2^20 inputs per theorem/contract.
- `by test(sample(10000))` runs 10,000 deterministic SplitMix64 cases per obligation.
- `safec --judge` emits and independently checks the core file.

Today, staleness is tracked at the **whole-file** level (`spec/modules-and-tooling.md` §5). Editing a comment, reformatting whitespace, renaming a local variable, or modifying an unrelated function in the same `.sc` file invalidates the file's hash and forces every `by test` and `by proof` obligation in that unit to re-run from scratch.

Because SafeC's proof core (`spec/rules.md` §C) and `by test` runner (§B.2, fixed-seed SplitMix64) are **100% deterministic and pure**, an obligation's result depends *only* on its normalized core representation and target arithmetic widths — never on comments, formatting, line numbers, local binder names, or unrelated items in the file.

---

## 2. Design

Introduce an optional, unobservable, content-addressed verification cache keyed by a **SHA-256 obligation hash**.

### 2.1 What Goes Into the Obligation Key (`obligation_hash`)

For each obligation (a `theorem`/`law` or function `ensures` contract), compute `SHA-256` over a canonical binary serialization of:

1. **Cache format & checker version:** `(cache_schema_version, compiler_proof_core_version)` (and `judge_version` when `--judge` is enabled).
2. **Arithmetic environment:** target `usize` / `isize` / pointer bit widths (`spec/rules.md` D.3) and `prelude/laws.sc` SHA-256 hash (`spec/rules.md` B.9).
3. **Alpha-normalized proposition & discharge mode:**
   - Bound parameter and local names replaced by **de Bruijn indices** (so renaming `n` to `k` produces the identical hash).
   - Comments, whitespace, source spans, and surface-head choice (`theorem` vs `law`, `comptime fn`) stripped.
   - Discharge mode (`by proof`, `by test(all())`, `by test(lo..hi)`, `by test(sample(N))`, `by assume("...")`, `by check(name)`).
4. **Transitive pure closure:**
   - For `by proof`: the alpha-normalized core proof term + the alpha-normalized bodies of every function unfolded by the proof + the `(proposition_hash, status, assumption_set)` of every cited lemma (including cross-unit lemmas).
   - For `by test(D)`: the alpha-normalized bodies of the tested functions + `D` (domain bounds or sample count `N`).

### 2.2 Cached Value

Each cache entry stores:
- `status`: `proved` | `proved assuming: [...]` | `tested over D` | `assumed: ...`
- `judge_verified`: `bool` (whether `judge` independently verified this exact `obligation_hash`)
- `assumptions`: canonical sorted list of assumption names (hashes)

> **Failed and `open` obligations are never cached:** only passing (`proved`, `proved assuming`, `tested`) results are written, so diagnostics with accurate current source spans are always produced on failure.

### 2.3 Cache Location and CLI Controls

- **Default directory:** `${SAFEC_CACHE_DIR:-$XDG_CACHE_HOME/safec/verify}` (or `--out-dir/.safec-cache` when `--out-dir` is set).
- **CLI flags:**
  - `--no-verify-cache` — bypass reads and writes (always re-run proofs, tests, and `judge`).
  - `--verify-cache=DIR` — override cache directory (supports shared CI caches).
- **Build report (`--report`):** notes cache hit/miss counts (`verify_cache: 14 hits, 2 misses`); never changes obligation status or gate decisions (`--require`).

---

## 3. Soundness & Trust Boundary

1. **Unobservability:** Because `by proof` and `by test` are deterministic and pure (`E503`/`E513`), a cache hit is guaranteed to yield the exact same status and assumption set as re-running the checker.
2. **Independent `judge` integrity:** A cache entry without `judge_verified == true` is **never** accepted when `--judge` is requested; `--judge` runs `judge` on the core file and upgrades the entry only after `judge` exits `0`.
3. **Strict builds & CI:** `--no-verify-cache` provides a one-flag escape hatch for cold, zero-trust release audits.
4. **Cross-unit proof safety:** Because cross-unit unfolded function bodies enter the hash directly, changing a `pub` function's implementation in another unit automatically changes `obligation_hash` (cache miss) and re-checks the proof.

---

## 4. Implementation Impact

- **Zero language or syntax changes.**
- **Zero C99 lowering changes.**
- **Natural fit with `judge` core files:** the core file format (`spec/rules.md` D.3) already strips surface syntax and spans; alpha-normalizing local binders to de Bruijn indices before hashing is a small pass (~150–250 lines of C).
- **Payoff:** Near-instant incremental rebuilds on files with `by test(all())` / `by test(sample(10000))` and proofs; formatting, commenting, and local refactoring never trigger Step-7 re-verification.
