# Survey: test-case sources under `refs/` for Craft translation

Surveyed 2026-12-11. Goal: find more candidate programs beyond
`refs/c-testsuite` (already fully ported to `ext-tests/c-tests`, 220/220
passing) that we can translate into Craft under `ext-tests/`, keeping the
same discipline: exercise the front end (and later `craft build`) with
real-world C-level and language-level programs.

Sources inspected: `refs/zig/`, `refs/rust/` (rustc tree),
`refs/rust/src/gcc/` (GCC tree), `refs/rust/src/llvm-project/clang/`
(Clang tree).

## Inventory at a glance

| Source | Area | Cases | Language | Shape | Priority |
|---|---|---:|---|---|---|
| gcc | `gcc/testsuite/gcc.c-torture/execute` | 1926 | C | runnable, exit-0/abort convention | **high** |
| gcc | `gcc/testsuite/gcc.dg/cpp` | 567 | C | preprocessor diagnostics | medium |
| gcc | `gcc/testsuite/gcc.dg/format` | 190 | C | printf/scanf format checks | medium |
| gcc | `gcc/testsuite/gcc.dg/torture` | 2318 | C | `dg-do run`, `__builtin_*` heavy | medium |
| gcc | `gcc/testsuite/gcc.c-torture/compile` | 2017 | C | compile-only | low |
| gcc | `gcc/testsuite/c-c++-common` | 3485 | C/C++ | shared C subset usable | medium |
| gcc | `gcc/testsuite/gcc.dg/{tree-ssa,vect,analyzer,...}` | ~7000 | C | optimizer/vector/target-specific | low |
| clang | `clang/test/C/{C99,C11,C23,C2y,drs}` | 147 | C | WG14 conformance, `-verify` | **high** |
| clang | `clang/test/Parser` | 114 | C | parse-level errors | medium |
| clang | `clang/test/Sema` | 1163 | C | type/semantic errors | medium |
| clang | `clang/test/CodeGen` | 5770 | C | expected LLVM IR | low (until IR output) |
| zig | `test/behavior` (+ 7 subdirs) | 119+ | Zig | runtime semantics asserts | medium |
| zig | `test/safety` + `test/errors` | 1159 | Zig | single-file fixtures, exit/error checks | medium |
| zig | `test/c` | 11 | Zig | C ABI (`std.c`) wrappers | low-medium |
| rust | `tests/` (ui, mir-opt, codegen…) | 27790 | Rust | rustc diagnostics/codegen | low (later, for traits/generics) |

## 1. GCC — `refs/rust/src/gcc/gcc/testsuite/` (highest value)

### `gcc.c-torture/execute` — 1926 runnable C programs (priority: high)

The classic torture suite: every file is a `main()`-bearing program that
signals success by `exit(0)` and failure by `abort()`. This maps 1:1 onto
our runner's `run:` expectation once we treat `abort`/`exit` as libc
externs (same trick as `printf` in c-tests). Programs cover arithmetic,
conversions, pointers, structs/unions, bitfields, control flow — exactly
the C-equivalent subset Craft targets.

Samples seen: `20000112-1.c` (`strchr` format probing), `20000217-1.c`
(unsigned short wrap-around comparison), `20000402-1.c` (64-bit division
against `limits.h` bounds).

Translation notes: many files use K&R-style parameter declarations
(`special_format (fmt) const char *fmt;`) and declare `void abort(void);
void exit(int);` inline — both fine once we normalize to Craft `fn` with
typed params. Skip files needing `__builtin_*` or target pragmas.

### `gcc.dg/` sub-directories worth mining

- **`cpp` (567)** — preprocessor behaviour; directly extends the
  hand-expanded-macro experience from c-tests (`needs-cpp` tag).
- **`format` (190)** — printf/scanf format-string checking; pairs with
  our `extern "C" { fn printf(...) }` declarations.
- **`torture` (2318)** — `dg-do run` cases; richer but heavier on
  `__builtin_mempcpy`-style intrinsics — cherry-pick.
- **`dfp` (122)** — decimal floating point; interesting for `f64`
  semantics later.
- Skip `vect` (2567, vector extensions), `vmx`/`altivec` (target-specific
  intrinsics), `gomp`/`lto`/`ipa`/`graphite` (optimizer-internal).

### `c-c++-common` (3485)

Shared C/C++ cases; the C-only subset is usable, tags do the filtering.

### Directives mapping

`{ dg-do run }` → our `// run:` header; `{ dg-error ... }` → expected
diagnostics (check mode). Same idea as the `.tags`/`.expected` files in
c-testsuite.

## 2. Clang — `refs/rust/src/llvm-project/clang/test/` (priority: medium-high)

### `C/` — 147 WG14 conformance tests (priority: high within clang)

`C99` (19), `C11` (16), `C23` (37), `C2y` (48), `drs` (27). Files are
named after WG14 N-numbers or DRs and carry `-verify` RUN lines with
`expected-error`/`expected-warning` annotations — e.g. `C/C99/n448.c`
(restricted pointers), `C/drs/dr011.c`. These are small, focused, and
probe exactly the corners (storage classes, `restrict`, type qualifiers,
literals) where Craft's parser/sema can earn its keep.

### `Parser` (114) and `Sema` (1163) — diagnostics mode (priority: medium)

Parse- and type-level error cases with `expected-error {{...}}` comments
(e.g. `Parser/argument_qualified.c`, `Sema/2009-07-17-VoidParameter.c`).
Natural fit for a check-mode area that compares Craft diagnostics, once
the runner grows expected-diagnostic support.

### `CodeGen` (5770) — low priority

Expectations are LLVM IR dumps; relevant only when Craft's C back end
grows IR-level checking. Revisit after `craft build` lands.

## 3. Zig — `refs/zig/test/` (priority: medium)

Zig-language tests, so translation is Zig→Craft rather than C→Craft, but
they probe language semantics Craft shares.

### `behavior/` — 119 files (+7 subdirs) (priority: medium)

Runtime-semantics asserts: integer truncation/casts (`basic.zig`,
`cast_int.zig`), bool semantics (`bool.zig`), shifts, bit packing,
enums, unions, defer, error sets. E.g. `basic.zig` checks `@truncate`
across power-of-two and non-power-of-two widths — a good cast-semantics
checklist for Craft.

### `safety/` + `errors/` — 1159 single-file fixtures (priority: medium)

Each is a `#zig build-*` block embedding one `test.zig` plus a
`#check exit "0"` / expected-error footer (e.g.
`safety/signed_shift_left_overflow`, `errors/add_assign_on_undefined_value`).
They cover overflow, shift overflow, null/misaligned pointers, union
activity — the safety corners. Format is easy to parse into our
`run:`/diagnostics headers.

### `c/` — 11 files (priority: low-medium)

`std.c` wrappers (`ctype.zig`, `stdlib/`, `strings.zig`, `wchar.zig`):
C library behaviour seen through Zig — useful cross-checks for the libc
extern declarations we already write.

## 4. Rust — `refs/rust/` and `refs/rust/tests/` (priority: low, for now)

27790 `.rs` files: compile-test `ui/` diagnostics, `mir-opt`, `codegen`,
`assembly-gcc`, plus `library/` unit tests. Rust is outside the
C-equivalent subset, so these matter later — for Craft's own
traits/generics/`Option`/`Result` story (ch08 of the book) rather than
the C-port areas. `tests/assembly-gcc` is the one GCC-flavoured pocket.

## Suggested `ext-tests/` layout

```
ext-tests/
  c-tests/          done — 220/220 (refs/c-testsuite)
  gcc-torture/      gcc.c-torture/execute, run mode       (first batch)
  gcc-dg/           gcc.dg cpp+format+selected, check    (second)
  clang-c/          clang/test/C + Parser/Sema picks     (second)
  zig-tests/        behavior + safety/errors fixtures    (third)
```

Each area follows the c-tests contract: `mode`, `run.sh`, `README.md`, one
`ok_NNNNN.craft` per source case with `// source:`, `// tags:`, `// run:` and
`// c-note:` headers. The C→Craft contract itself is shared and lives at
`ext-tests/TRANSLATION.md`.

## Recommended first batches

1. **gcc-torture**: `20000112-1.c`, `20000217-1.c`, `20000402-1.c`, then
   sweep the `2000*` PR-numbered files (simplest style).
2. **clang-c**: `C/C99/n448.c`, `C/drs/dr011.c`, `C/C23/n2322.c`,
   `Sema/2009-07-17-VoidParameter.c` — validate diagnostics output first.
3. **zig-tests**: `safety/signed_shift_left_overflow`,
   `behavior/basic.zig` (truncate cases), `behavior/bool.zig`.

## Selection criteria (what to skip)

- Target/intrinsic-heavy: `vmx`, `vect`, `altivec`, `arm*`, `x86*` dirs.
- Non-C languages: `gfortran`, `go`, `objc`, `ada`, `cobol`, `gm2`.
- Optimizer-internal: `tree-ssa`, `ipa`, `lto`, `graphite`, `analyzer`
  (keep `analyzer` for a later lint-focused area).
- Cases dominated by `__builtin_*` until the back end provides them —
  tag and defer, like `needs-cpp` did in c-tests.