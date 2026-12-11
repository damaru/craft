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

Batches 1-4 done: the first 130 `cpp` cases (19921210-1 …
c23-trigraphs-2) — 78 translated (PASS), 51 skip-only (pure
preprocessor-error/warning/diagnostic tests), 1 xfail (20000209-2:
item-level `const` arrays hit E601 HX_ARRAY — the ct interpreter does
not evaluate array literals yet). `__LINE__`/`__COUNTER__` cases pin
the hand-resolved value with a `c-note:`; neither has a SafeC token.
Next: the rest of `cpp`, then `format`.

## Running

```
sh ext-tests/gcc-dg/run.sh
```