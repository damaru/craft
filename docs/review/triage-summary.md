# Review triage summary (v0)

Two reviews were triaged against `993b8ff` in worktree `safec-review-triage0`
(branch `review-triage0`). Nothing was fixed. Per-finding verdicts and evidence:

- `docs/review/triage-gemini.md` — 60 rows
- `docs/review/triage-neon.md` — 196 rows

Both reviews' items are split where a single bullet bundled independent claims
(e.g. gemini 3.2, 3.3, 3.6; neon D-M4, SM-H3, SM-H7), so the row count is higher
than the number of labelled findings.

## Verdict counts

| subsystem | REPRODUCES | STALE | NOT A DEFECT | UNVERIFIABLE | total |
|---|---:|---:|---:|---:|---:|
| driver | 16 | 0 | 0 | 0 | 16 |
| base / runtime / build | 9 | 0 | 3 | 1 | 13 |
| syntax (lexer, parser, AST) | 23 | 0 | 1 | 0 | 24 |
| sema 4A (modules, `.sci`, pragmas) | 21 | 1 | 1 | 0 | 23 |
| sema 4B (types, traits) | 17 | 0 | 1 | 0 | 18 |
| sema 4C (expr, pattern, borrow) | 23 | 0 | 1 | 0 | 24 |
| sema 4D (HIR build / verify) | 9 | 0 | 0 | 0 | 9 |
| ct (interp, macros) | 30 | 3 | 0 | 0 | 33 |
| lower (emit) | 33 | 0 | 3 | 0 | 36 |
| gemini review (all sections) | 51 | 1 | 7 | 1 | 60 |
| **total (both reviews)** | **232** | **5** | **17** | **2** | **256** |

The gemini rows are not distributed per subsystem in its own sections, so they
are counted separately to avoid double counting.

**Headline:** the tree has moved a long way, but not as far as the review dates
suggest. Of 256 claims only **5 are stale** and **17 are wrong** (mostly misreads
of C semantics, dead code, or an unreachable precondition). Nearly everything
else still reproduces — the reviews were largely accurate, and the hot spots are
arena overflows, CT interpreter semantics, and the emitter's bypassed helpers.

## Fix first, ordered by severity × likelihood of being real

Each of these is proven with a transcript or an exact code path, and each is
reached by ordinary source, not by a corrupt file or a hostile filesystem.

1. **`inject.c:47-52` first-token stack overflow** (D-C2, gemini 2.4) — proven
   with ASan from a single `--inject-diag` argument; an 8-byte-choice overflow of
   a 64-byte stack buffer with attacker-controlled length. Highest severity per
   unit of work: one bounds check.
2. **`hir_block` overruns `out.v` on any multi-statement `when`** (SH-C1) — the
   allocation is `n->list.n`, the expansion writes `seq->list.n`; every
   `when (…) { a; b; }` in a block overflows. ASan cannot see it (arena block),
   which is exactly why it should be fixed first.
3. **`bind_args` overruns `argv` by one pointer whenever a rest parameter gets
   zero arguments** (CM-C1) — the most common varargs shape; for two fixed
   parameters the 16-byte arena slot is exactly full and the write lands in the
   next allocation.
4. **`subst_list` overruns on any multi-element list splice** (SY-C1, gemini 2.1)
   — same class, in the macro core.
5. **`aggs_of`/`add_dep` overruns `deps.v` when a struct field is a prelude or
   imported ADT** (LE-C5) — `deps.v` is sized to this unit's aggregate count but
   `add_dep` appends foreign ADTs with no bound.
6. **`build_multi` frees uninitialised `jobs[i].opath`/`cpath`** (D-C1, gemini
   2.2) — every failing multi-unit build and every `--emit-c`; `= {0}` fixes it.
7. **`unify.c:91-97` binds a variable to a type containing itself** (ST-C3) —
   skips `ty_occurs`, so `ty_zonk` can recurse forever; a type-checker hang, not
   a diagnostic.
8. **Recursive ADT and cyclic alias stack overflow** (ST-H3, gemini 3.5b, SH-H3)
   — proven: `AddressSanitizer: stack-overflow in is_held src/sema/adt_host.c:31`
   and in `adt_ty src/sema/ty_elab.c:252`. `struct S { s: S }` is accepted by the
   checker, so the crash is one `var b: S = a;` away.
9. **Exclusive borrow through a shared reference** (SE-C3, ST-H1) — proven:
   `var p: ref(S) = &s; const m: mut(i32) = ^p.x;` is accepted. A soundness hole
   in the headline guarantee.
10. **CT division of `u64` SIGFPEs** (CT-C1, gemini 2.9) — proven with UBSan
    (`division of -9223372036854775808 by -1`), and unsigned comparisons of
    values with the top bit set are inverted. Compile-time code only, but it
    crashes the compiler.
11. **Compound assignments bypass every checked helper** (LE-C3, gemini 2.7a) —
    `+=`, `-=`, `*=`, `/=`, `%=`, `<<=`, `>>=` print raw C operators, so the
    language's overflow/shift guarantees are absent for the most common
    arithmetic form. Same for float→int casts (LE-C4).
12. **Out-of-range integer literals are silently accepted for u64** (SY-H1,
    gemini 3.2a) — `var b: u64 = 18446744073709551616;` checks clean and lowers
    to `UINT64_MAX`; `TF_BIGINT` is never turned into `NF_OVERFLOW`.
13. **`return` inside a block expression is swallowed** (CT-H7) — `var x = { return 1; }; return 2;` yields 2. Silent wrong answer at compile time.
14. **`pragma(align(N))` is clobbered by a later aggregate pragma** (SM-H7b,
    proven: `pragma(align(16)) pragma(packed)` reports align 1), and **duplicate
    `pragma(target_features)` writes past `features`** (SM-H7d, proven accepted
    with no diagnostic).
15. **`cmd_compile` omits `tcfg.test_mode`** (D-M4) — one line, and it changes
    the `.sci` config hash, so a `compile` after a `check` can look stale.

## Where I disagree with the reviews

- **`ns_grow` / `nameset_add` (gemini 2.6, neon LH-H1), rated Critical/High:**
  the resize is indeed broken, but `nameset_add` and `cname_escape` have no
  production caller — the only user is `tests/unit/test_lw_cnames.c`, which adds
  three names and never grows. "Every header identifier is lost once n > 24"
  cannot happen. **NOT A DEFECT** today; fix before the first caller.
- **`cname_escape` unused (gemini 3.4c):** true that it is unused, but the
  consequence ("C keywords in field/variant/foreign names are emitted verbatim")
  is wrong — `emit_name` prefixes every non-function def (`p_`, `l_`, `g_`,
  `d_`), so a field named `int` becomes `d_int`.
- **`CO_FN_LIT` unchecked coercion (ST-C2):** the guard only fires when the
  closure has no function type yet; a mismatched signature is rejected —
  `var f: (i64) -> i64 = (x: i32) -> i32 => x;` gives `E300 … cannot unify 'i64'
  with 'i32'`. **NOT A DEFECT.**
- **`sc_cstr` OOB read (B-H1):** the read is inside `#ifndef NDEBUG` and is an
  assertion about an already-broken invariant; no API produces an unterminated
  `sc_str`. **NOT A DEFECT** (the `-DNDEBUG` observation is the point of an
  assert).
- **`_Alignof` is not C99 (LH-H5, gemini 3.4):** the emitted C is compiled with
  `-std=c11` (`cmd_build.c:343`), so `_Alignof` is standard there. **NOT A
  DEFECT.** Conversely LH-H6 (empty `struct {}`) is real but only a `-Wpedantic`
  diagnostic, because the generated C is *not* built with `-Werror`.
- **`chelp_shift.c` missing its include (LH-H3, gemini 3.4g):** the emitting
  function does `cw_include(w, "safec_trap.h", true)` itself. **NOT A DEFECT.**
- **Wrong FNV-1a basis (gemini 3.8a, B-M3):** the value is used only as an
  internal hash seed; nothing compares it with an external FNV implementation.
  The comment is wrong, not the code. **NOT A DEFECT.**
- **`rust`-style `rotr(x, 0)` (gemini 3.8b):** the only call sites pass SHA-256
  rotation constants; `n == 0` never occurs. **NOT A DEFECT.**
- **`modules_find` use-after-free (SM-H6):** `dir` is freed before `out->tried`
  is returned, but nothing ever reads `ModFind.tried` (`grep` finds no consumer).
  A dangling pointer with no reader. **NOT A DEFECT.**
- **Range pattern crossing zero (SE-H1):** claimed to reject `-a..=b`; it does
  not — `match x { -5..=5 => … }` checks clean, because `const_int` does not fold
  the prefix `-`. **NOT A DEFECT** as stated (the `return true` branch is still
  suspicious).
- **`cx->fn` never assigned / CT call state unsaved (CT-M1):** `calltrace.c`
  saves and restores `fn`, `ret`, `returned`, `broke`, `continued`, `block`,
  `scope`, `seq`, and `cx->fn` is assigned from the callee. **STALE.**
- **`match_group` mismatched closer, `push_node_as` origin, `HP_OR` trapping,
  `HX_BLOCK` return, CT short-circuit, `CT-H4` i32 literals:** all still
  reproduce; the review was right on these, and I have transcripts for the last
  three.
- **`ct_intrinsic_raw_arg` never called / `meta.concat` in expression position
  (CM-H8):** `interp_call.c:470` calls it, and a `concat("a","b") == "ab"`
  macro returns true. **STALE.**
- **`ct_rest_cat` ignoring `flags2` (CM-H2):** categories are now derived from
  the declared refinement type name (`cat_from_type`), with the interface
  carrying `(rest cat)`/`(cat …)`; the `flags2` path no longer exists. **STALE.**
- **`ns_grow`, `cterm_arith` 8-slot registry, `item_ty` `table[]` pointers,
  `adt_host`/`layout_ops` singletons:** all real, all latent — none is reachable
  from a single compiler run because there is exactly one `Sema`/`TyCtx` per
  process (plus the prelude in the same `Sema`). They need a harness that holds
  several live contexts. Marked REPRODUCES (latent) rather than REPRODUCES.

## Two findings I could not settle

- **B-H3** `srcmap.c` `len == UINT32_MAX` wraparound: needs a 32-bit host;
  `--ptr-bits 32` is a target model, not a host-width change.
- **gemini 2.9d** `1 << (bits - 1)` with `bits == 0`: no producer of a `CtVal`
  with `bits == 0` exists, so the operand cannot be constructed.

## Gates

```
make -C compiler            # rc=0
make -C compiler hdrcheck   # rc=0
make -C compiler test       # rc=0  (all targets: test-unit test-conf test-cli test-syntax-scripts)
```
