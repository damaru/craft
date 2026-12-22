# E401 migration — reviewed clang-c tests (batch `migration-e401-1`)

Scope: the 113 names in `/tmp/e401-reviewed.txt` — already-reviewed `ext-tests/clang-c/`
tests that `7fa4408` (ISS-173) broke by requiring `unsafe` for any read, write or
borrow of a top-level `var` global. Baseline: 806 E401 diagnostics over those
files, every one of them the only error in its file.

Work stayed inside the 113 files. No `compiler/src/` or header change, no
`probe-batch.sh`, no `tests.md`, no `// xfail:` line added, and the unreviewed
552-601 slice was not touched.

## Result

| | |
| --- | --- |
| files repaired | **113 / 113** |
| files clean under `craft check` | **113** (0 diagnostics of any code) |
| E401 diagnostics left | **0** (from 806) |
| files that also build + run (exit 0) | **112** |
| files that cannot build | **1** — `ok_address-constant.craft`, ISS-180 (see below) |

Verification: `craft check` on all 113 (silent), `craft build -o` on all 113,
then each binary run with a 10 s timeout — every one exited 0.

## Approach and split

- **223 globals in 69 files became `const`** — the best fix, taken whenever the
  global is only ever read *and* the item-level `const` initialiser actually
  works today.
- **419 `unsafe { ... }` blocks in 76 files** (statement form) for the 266
  `var` globals that had to stay mutable or non-scalar. 370 are single-statement
  wraps (`unsafe { atom += 1; }`, `unsafe { return gimbal; }`,
  `unsafe { if (g[1] != 3) { bad += 1; } }`); **49 are whole function bodies**
  in 16 files, used only where a `var` global is read in a local declaration's
  initialiser (`var old: i32 = atom;`), where no statement-form wrap can keep
  the local in scope.
- Split by file: 37 const-only, 44 unsafe-only, 32 mixed.

Why a global kept `var` (globals actually reached by an E401, not just declared):

| reason | globals |
| --- | --- |
| mutated in the file (`+=`, assignment, `&G` borrow) | 94 |
| array type (`[N]T` — a const array initialiser does not lower) | 38 |
| struct-literal initialiser (const is E601, ISS-181) | 22 |
| array-literal initialiser (not lowerable, ISS-181 note) | 16 |
| fn-pointer type (const is E511, ISS-181 note) | 15 |
| float initialiser (const is E603, **ISS-184**, new) | 4 |
| no initialiser (`const` needs one, E116) | 1 |

Known-gap handling: no `unsafe { expr }` was used in expression position
(ISS-182); everything is the statement form. Every file keeps exactly one
`// review:` line, directly after `// tags:`, rewritten to
`// review: fixed E401 migration: …` — naming the count and kind of fix, and
appending `; earlier review: …` where the previous line recorded an older
repair, so no review history was dropped.

## The one file that cannot build

`ok_address-constant.craft`: after ISS-165/ISS-166 fixed the pointer-valued
elements, the file-scope `array` initialiser still needs `unsafe`, because `i`,
`a` and `s` are `var` globals. `= unsafe { [ … ] };` checks clean, but the
emitter rejects a file-scope initialiser inside an unsafe block
(`global initialiser of 'array' is not lowerable`) — that is **ISS-180**. The
const escape is closed as well (`const a: [1]i32 = [0]` does not lower; a const
struct literal is E601). The c-note and review line now say this, replacing the
stale ISS-165 attribution. This file's build was already unavailable for the
area (build/run stay unavailable, `craft check` is what it gates).

## Issues

- **ISS-184 (new)** — item-level `const` with a float initialiser is
  `E603: a float in compile-time code`, though spec §6.4/Q119 allow a float
  constant expression to initialise a top-level `const`. Found with
  `const f: f64 = 1.5;`; it blocked the const fix for 4 read-only f64 globals
  (`ok_align-x86-abi7`, `ok_anonymous-struct-union`, `ok_atomic-expr`,
  `ok_attr-riscv-rvv-vector-bits`). Deduped: no existing issue covers it; it is
  the scalar-shaped member of the ISS-181 family, whose note already covers the
  array (`not lowerable`) and fn-pointer (E511) members.
- **ISS-180 (note appended, not new)** — confirming repro and the
  `ok_address-constant` corpus case; also records that the const alternatives
  are blocked by ISS-181.
- No other new defect: everything else hit only ISS-181/ISS-182/ISS-180.

## Per-file record

Every repaired file carries its own one-line summary in `// review:`; the
globals converted to `const` are also visible as the `var`→`const` flip in the
item declarations, so no separate per-file table is kept here.
