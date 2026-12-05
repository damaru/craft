# Neon Review of `opus-review.md` and Opus's Uncommitted Spec Fixes

Date: 2026-12-05
Reviewer: Gemini 4 Neon
Baseline commit: `2bf7fad` (`docs: update language comparison table with completed SafeC specs`)
Reviewed state: working tree on top of `2bf7fad` (19 modified files, +2166/-1011, plus `spec/grammar.md`).
Status: **Decisions recorded and applied (2026-12-05).** §4 #1 → Q134 (grammar.md, language §7.1); #2 → Q135 (generics §5, BC §10.6); #3, #5, #6 applied directly (language.md, research-docs/comparision.md); #4 → `spec/examples/print-types.sc` rewritten. The seven policy changes of §3 are accepted as recorded in their Q rows.

---

## 1. Validation of `opus-review.md` claims against commit `2bf7fad`

Every major soundness and consistency claim in `opus-review.md` is valid against `2bf7fad`:

1. **§1.1 Zero-init creates null borrows, functions, and `own`:** **Valid.** At `2bf7fad`, `language.md` §6.1 exempted only `own(T)`, so `var r: ref(i32);` and omitted `ref(a, T)` struct fields produced null borrows, and `alloc_own(T)` zero-initialized `own(U)` fields.
2. **§1.2 `var` globals are an aliasing and data-race hole:** **Valid.** `language.md` §6.4 allowed safe access to top-level `var`, while `borrow-checker.md` is per-function and `concurrency.md` allowed tasks to call any function.
3. **§1.3 `dyn_ref` allows mutation through a shared borrow:** **Valid.** `generics.md` §5 allowed `self: mut(T)` on `dyn_ref(a, R)` (`const void *data`).
4. **§1.4 `gc(T)` handles inside `own`/arena are invisible to Boehm:** **Valid.** Boehm does not scan `calloc` or custom arena buffers by default.
5. **§1.5 `str` has no lifetime:** **Valid.** Non-static `str` values (`s[lo..hi]`, `Dyn.as_str()`, `ErrObj`) had no lifetime tracking.
6. **§1.6 C.3a facts invalidated by syntax, not aliasing:** **Valid.** Writes through `m = ^v; *m = 0;`, mutating closures, or `start`/`spawn` tasks did not mention `v` syntactically and left stale facts in `G`.
7. **§1.7 `Copy => Sync` rule is unsound:** **Valid.** `concurrency.md` §3 granted `Sync` to `Copy` value types, which included `ptr(T)`, `gc(T)`, and `Dyn` (whose `List`/`Map` mutate via interior-mutability cells).
8. **§1.8 Macro splices inherit the macro's `unsafe`:** **Valid.** `print.sc` spliced `$x` directly inside `unsafe { ... }`, silently elevating caller expressions to `unsafe`.
9. **§2, §4, §5 (C99 purity, missing `Drop`, missing lifetime variance):** **Valid.** `concurrency.md` and `memory.md` leaked C11 headers/attributes into generated C99; `MutexGuard`/`Rc`/`Arc`/`Arena`/`dyn_own` relied on destructors without a `Drop` requirement; `borrow-checker.md` lacked outlives and variance rules.

---

## 2. Assessment of Opus's fixes

The fixes are thorough and resolve almost all issues cleanly:
- `Zeroable` requirement (§6.1, §4.3a, §4.3b, §11.2) and `alloc_own(expr)` / `alloc_zeroed(T)` split (Q86).
- `Drop` requirement and recursive drop order (`borrow-checker.md` §10.1, §10.3).
- `dyn_mut(a, R)` separating exclusive trait objects from `dyn_ref(a, R)` (`generics.md` §5).
- `str(a)` with `static` lifetime (`language.md` §4.4, `borrow-checker.md` §10.6).
- Structural `Send`/`Sync` table + `unsafe satisfy` (`concurrency.md` §3).
- C.3a invalidation on `Mut` loan creation (`rules.md` §C.3a).
- Hygienic `unsafe` for `$name` splices (`language.md` §3.5, Q58).
- C99 thread binding keeping generated output C99 (`concurrency.md` §1, Q62).
- Variance and outlives rules (`borrow-checker.md` §10.6).
- Deterministic SplitMix64 `sample(n)` generator (`rules.md` §B.2, Q92).
- Complete 382-line formal grammar (`spec/grammar.md`).
- Zero remaining `v0.x` or broken `proofs.md` references across the spec.

---

## 3. Policy changes made by Opus (need explicit sign-off)

These are sound engineering choices, but they revise earlier explicit decisions:

1. **Conditional moves (`borrow-checker.md` §10.7, Q82):** changed `Owned` + `Moved`/`Freed` at a CFG join from a compile-time error to a static **edge-inserted drop** on each incoming `Owned` edge (still zero runtime drop flags, more ergonomic).
2. **Templates removed (`language.md` §3.5, Q99):** dropped `quote(...) {{ }}` templates in favor of monomorphised generics (`spec/generics.md`) + `fn @` compile-time functions.
3. **Cross-unit law unfolding (`rules.md` §B.2, Q98):** relaxed same-unit law placement to allow unfolding `pub` C.5-pure functions from imported units using interface body hashes.
4. **`usize` / `isize`:** introduced `usize`/`isize` for slice lengths and `Channel.new(cap: usize)` (previously `u64`).
5. **`PartialOrd`:** split/renamed ordering requirements in `rules.md`.
6. **Dynamic files (`spec/dyn.md`, Q101):** replaced the `--dynamic` compiler flag with per-file `pragma(dynamic);` and `list[...]` / `map{...}` literal prefixes.
7. **`or else` handler (`spec/errors.md`, Q126):** replaced `expr or (e) => { ... }` closure-style handler with block-style `expr or else (e) { ... }` so `return`/`break`/`continue` target the enclosing function/loop cleanly.

---

## 4. Remaining bugs and gaps found in Opus's working tree

1. **Grammar precedence bug in `spec/grammar.md` (lines 281–303):**
   - `range_borrow = [ "&" | "^" ] postfix_level "[" range "]"` is placed at `prefix_level` (level 3), not `postfix_level` (level 1). As a result, `a[0..n].len` and `s[lo..hi].len` cannot parse without parentheses (`(a[0..n]).len`).
   - `cast_level` (`as`, level 2) binds tighter than `prefix_level` (`&`/`^`/`*`, level 3). Thus `&x as dyn_ref(a, Shape)` (used by `generics.md` §5) and `^a as ^[]T` parse as `&(x as ...)` and `^(a as ...)` — the exact hazard `opus-review.md` §0 #7 flagged.
   - **Fix:** move `cast_level` looser than `prefix_level` (between prefix and `*`/`/`), and allow bare `a[lo..hi]` (without `&`/`^`) as a `postfix_op` so `a[lo..hi].len` parses directly.

2. **Soundness hole still open in `spec/generics.md` §5 (matches `generics-review.md` A1–A3):**
   - `dyn_own(R)` has no lifetime bound (`dyn_own(R + a)`), so `own(SliceIter(a, u8))` can coerce to `dyn_own(Iter)` and outlive `a` (use-after-free in safe code).
   - Object safety still fails to forbid `T` in non-receiver parameters (e.g. `fn equals(a: T, b: T)`), and its opening sentence ("receiver of every operation is one that the object's mode can supply") still contradicts its closing sentence ("Forming the object is allowed even when some operations are not callable through its mode").

3. **Contradiction in `spec/language.md` lines 351 and 1388 (Q68):**
   - Both places still write `alloc_own([0]T)`, which is now a compile error under Q86 (§11.2 splits `alloc_own(expr)` from `alloc_zeroed(T)`). Both should be `alloc_zeroed([0]T)`.

4. **Missed example `spec/examples/print-types.sc`:**
   - Line 3 still claims "the spec's explicit str-to-C-string conversion is not yet defined" (now `CStr` in `spec/memory.md` §4a, Q129).
   - Lines 11 and 17 still splice `$x` directly inside `unsafe { ... }` rather than binding a hygienic local first as `print.sc` now does for Q58.

5. **Drift in `research-docs/comparision.md` (line 25):**
   - Still lists `--dynamic` mode, which Q101 replaced with per-file `pragma(dynamic);` ("there is no `--dynamic` compiler flag").

6. **Minor omission in `spec/language.md` Annex A (`ERR` row):**
   - Still mentions only `expr or fallback`, omitting the `expr or else (e) { ... }` block form (Q126).
---

## 5. Decisions recorded (2026-12-05)

- **Section 3 (Opus policy changes #1–#7):** **All 7 accepted** (Q82 edge-inserted drops, Q99 templates removed, Q98 cross-unit `pub` pure unfolding, `usize`/`isize`, `PartialOrd`, Q101 `pragma(dynamic);`, Q126 `or else (e) { ... }`).
- **Section 4 #1 (Grammar precedence in `spec/grammar.md`):** **Option A** — move `cast_level` (`as`) looser than `prefix_level` (`&`/`^`/`*`), and add bare `postfix_level "[" range "]"` as a `postfix_op` so `a[0..n].len` and `&x as dyn_ref(a, Shape)` parse directly.
- **Section 4 #2 (`dyn_own` lifetimes & object safety in `spec/generics.md` §5):** **Option A** — keep `dyn_ref`/`dyn_mut`/`dyn_own` rather than `own(dyn(R))` so every `type` in SafeC stays statically sized (no unsized DST / `?Sized` machinery, matching `slice`/`slice_mut`/`str`); `dyn_own(R)` defaults to `static` lifetimes and `dyn_own(R + a)` allows borrowing payloads (matching Rust's `Box<dyn R + 'a>`); restrict `T` to receiver position only; forming an object is allowed even when some operations are not callable in its mode (calling them is E003); consuming `self: own(T)` call skips vtable `drop`.
- **Section 4 #3–#6 (Straight bug fixes):** **All accepted** — fix `alloc_own([0]T)` -> `alloc_zeroed([0]T)` (`spec/language.md` lines 351 and 1388), update `spec/examples/print-types.sc` (Q58/Q129), update `research-docs/comparision.md` (`pragma(dynamic);`), and add `expr or else (e) { ... }` to `spec/language.md` Annex A (`ERR` row).