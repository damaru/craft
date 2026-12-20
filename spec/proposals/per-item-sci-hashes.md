# Proposal: Fine-Grained Per-Item `.sci` Interface Hashes

Status: **Adopted and implemented (2026-12-20)** — `sci_item_hash` implemented in `compiler/src/sema/sci_hash.c` (`test_proof_cache.c`).
Amends: `spec/modules-and-tooling.md` §5 (compiling one unit, staleness, `.sci` interfaces).
Source: Unison content-addressed definitions (`unison-lang.org/docs/the-big-idea/`), Rust incremental query fingerprints, GHC `.hi` ABI hashes.

---

## 1. Problem

Today, `.sci` staleness in `spec/modules-and-tooling.md` §5 is **unit-granular**:
- Unit `A.sci` records the SHA-256 hash of `A.sc` and the whole-interface hash of every unit `A` imports.
- When `B.sc` is edited — even if the edit is a comment, whitespace change, private helper refactor, or body change to an ordinary `pub fn` whose signature and capability summary did not change — `B.sci`'s whole-interface hash changes.
- Every unit `A` that imports `B` (and transitively every unit importing `A`) becomes stale and must be recompiled and re-lowered to C99.

In large multi-file SafeC projects, this causes unnecessary rebuild cascades whenever a low-level utility module is edited.

---

## 2. Design

Split each `.sci` interface's staleness metadata into **three distinct hash layers** — preserving SafeC's exact separate-compilation semantics while eliminating false rebuild cascades.

### 2.1 Hash Layers Inside `UNIT.sci`

1. **`self_source_hash`** (internal to `UNIT`, never compared by importers):
   - SHA-256 of `UNIT.sc`, its `meta.embed` files, and its target configuration hash.
   - Used only to decide whether `UNIT.sc` itself needs recompilation.
2. **`export_abi_hash`** (whole-export fingerprint, comments/spans stripped):
   - Hash of the sorted list of all `pub` item hashes (`item_hash`) plus the unit's `satisfy` coherence table and `pub` re-exports.
   - If `UNIT.sc` is recompiled and its `export_abi_hash` is **unchanged**, `UNIT.sci` is updated *without* invalidating any importer!
3. **Per-item hashes (`item_hashes` table)** — keyed by item name, split into up to four sub-hashes depending on how an importer actually uses the item:

| Sub-hash | Covers | Invalidates importer only when importer... |
|---|---|---|
| `sig_hash` | Normalized `pub` type signature, `where` bounds, `requires`/`ensures` surface, C symbol name, capability summary (`spec/bindings.md` §1.4) | calls the function or references the type |
| `layout_hash` | Struct/enum/union field types, order, `pragma(packed)`/`align`, enum discriminants | accesses fields, constructs literals, matches variants, or computes `sizeof`/`alignof` |
| `body_hash` | Alpha-normalized body (for generics, `comptime fn`/`macro`, `const` values, and `pub fn` unfolded by proofs) | instantiates the generic, expands the `macro`/`comptime fn`, evaluates the `const`, or unfolds the `pub fn` in a `theorem` |
| `status_hash` | Obligation status (`proved`/`tested`/`assumed`) and assumption set | cites the `theorem` as a lemma (or at whole-program link gate) |

### 2.2 Per-Item Dependency Recording in Importers

When unit `A` compiles against `B.sci`, `A.sci` records **only the exact `(B, item_name, sub_hash_kind, hash)` tuples** that `A` actually read during Steps 3–7:

- Calling `B.foo(1)` records `(B, foo, sig_hash, H1)`.
- Constructing `B.Point { x: 1, y: 2 }` records `(B, Point, layout_hash, H2)`.
- Expanding `B.my_macro(...)` records `(B, my_macro, body_hash, H3)`.
- Unfolding `B.helper(...)` inside a `theorem` records `(B, helper, body_hash, H4)` (generalizing `spec/rules.md` §B.2, Q98).
- Satisfaction coherence (`satisfy` table of `B`) records `(B, $coherence, H5)` so adding/changing a `pub` `satisfy` is always seen by downstream generic checks.

### 2.3 Staleness Check Algorithm

Before reading `A.sci`:
1. Check `A`'s own `self_source_hash` (source file, `meta.embed` files, target configuration hash). If changed → recompile `A`.
2. For each imported unit `B` referenced by `A.sci`:
   - Ensure `B.sci` is current (recursively).
   - Fast path: if `B.sci`'s `export_abi_hash` matches what `A.sci` recorded → `B` is **clean** (skip per-item checks).
   - Fine-grained path: compare each `(B, item, kind, hash)` recorded in `A.sci` against `B.sci`'s current `item_hashes`. If **all** match → `A.sci` is **still current** (update `A.sci`'s cached `export_abi_hash` for `B` without recompiling `A`!).
   - If any recorded item hash differs (or an item was removed, or an unqualified `include(B)` gained a colliding name) → recompile `A`.

---

## 3. Concrete Rebuild Matrix

| Edit in `B.sc` | `B.sc` rebuilt? | Importer `A.sc` (calls `B.foo`) rebuilt? |
|---|---|---|
| Edit comments / whitespace | Yes (fast) | **No** (`export_abi_hash` unchanged) |
| Edit private `fn` in `B.sc` | Yes | **No** (`export_abi_hash` unchanged) |
| Edit body of non-generic `pub fn B.foo` (same sig & caps) | Yes | **No** (`foo.sig_hash` unchanged; only relink!) |
| Edit body of `pub fn B.bar` (`A` does not use `bar`) | Yes | **No** (`bar` not in `A`'s recorded deps) |
| Add a new `pub fn B.baz` (`A` uses `use b = include(B)`) | Yes | **No** (qualified import cannot collide) |
| Change `B.foo`'s signature or capability summary | Yes | **Yes** (`foo.sig_hash` changed) |
| Edit body of generic `B.Stack` or `macro B.log` used by `A` | Yes | **Yes** (`body_hash` changed) |
| Edit body of `pub fn B.pure_fn` unfolded by a `theorem` in `A` | Yes | **Yes** (`body_hash` changed) |

---

## 4. Edge Cases & Soundness

- **Unqualified `include(B.sc);`:** adding a new `pub` item to `B` could cause an ambiguity error (**E203**) or shadow resolution in `A`. Therefore, an unqualified `include(B.sc);` also records `(B, $export_names, hash_of_pub_name_set)` so adding/removing a `pub` name re-checks `A`, whereas qualified `use b = include(B.sc);` does not!
- **Capability propagation:** because a function's transitive capability summary is included in `sig_hash`, making `B.foo` start using `std/fs` or `gc` changes `foo.sig_hash` and re-checks callers for **E214**.
- **Whole-program link checks (`spec/modules-and-tooling.md` §5):** unchanged — `safec build` / `safec link` still reads every unit's `.sci` for coherence, external C symbol uniqueness, prelude hash, and `--require` gate.
- **`--no-rebuild`:** reports **E404** only when an actual dependency hash changed, avoiding spurious failures on comment/private edits.
- **Zero language or C99 lowering changes.**
