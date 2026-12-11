# gcc-dg — selected gcc.dg cases ported to SafeC

Source: `refs/rust/src/gcc/gcc/testsuite/gcc.dg` (20049 C files total).
This area takes the diagnostic-flavoured sub-directories:

- `cpp` (567) — preprocessor behaviour; extends the hand-expanded-macro
  experience from c-tests (`needs-cpp` tag).
- `format` (190) — printf/scanf format-string checking.
- `torture` (2318) — cherry-picked `dg-do run` cases (heavy on
  `__builtin_*`; defer those).

Skipped: `vect`, `vmx`, `altivec`, `tree-ssa`, `ipa`, `lto`, `graphite`,
`analyzer` and target-specific dirs (see `../survey.md`).

## Contract

Same as `../c-tests`: C-equivalent SafeC subset, `mode` = check,
`ok_`/`err_`/`trap_` test files with `// source:`, `// tags:`,
`// run:`/`// expect:`/`// warn:` headers and `// c-note:` commentary.
GCC's `{ dg-do run }` / `{ dg-error ... }` directives map onto the
`// run:` and `// expect:` headers.

## Layout

```
mode        area mode (check)
run.sh      driver: compiler/tests/run.sh over this area only
README.md   this file
```

## Status

Trial batches 1-2 done: the first 10 `cpp` cases (19921210-1 …
19990409-1) — 7 translated (PASS), 3 skip-only (pure
preprocessor-error tests: 19951025-1, 19951227-1, 19960224-1).
`__LINE__` cases (19990119-1, 19990409-1) pin the hand-resolved line
number; `__LINE__` has no SafeC token. Next: the rest of `cpp`, then
`format`.

## Running

```
sh ext-tests/gcc-dg/run.sh
```