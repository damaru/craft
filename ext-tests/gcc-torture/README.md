# gcc-torture — gcc.c-torture/execute ported to Craft

Source: `refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute`
(1926 runnable C programs). Every program has a `main()` that signals
success with `exit(0)` and failure with `abort()`.

## Scope

The C-equivalent subset of Craft, same contract as `../c-tests`:
no borrow checker, no generics, no rules, no `own`/`gc`. See
`../TRANSLATION.md` for the normative C→Craft mapping and
`../survey.md` for the source survey and selection criteria.

Translation notes specific to this suite:

- `void abort(void); void exit(int);` declarations become `extern "C"`
  imports, like the libc externs in c-tests.
- K&R-style parameter declarations are normalized to typed Craft `fn`
  params.
- Cases dominated by `__builtin_*` intrinsics are tagged and deferred
  until the back end provides them.

## Layout

```
mode        area mode (check; becomes run when craft build lands)
run.sh      driver: compiler/tests/run.sh over this area only
ok_NNNNN.craft translation of NNNNN.c, named by the source stem
```

Each case carries the c-tests header contract: `// source:`, `// tags:`,
`// run:` (expected stdout; `// exit:` for the abort/exit convention),
and `// c-note:` comments explaining decisions.

## Status

1741 of 1926 translated and passing `craft check` (`check` mode); 185
skipped (`// skip:`: `__builtin_*` harness tests under `builtins/`,
`vector_size` types, computed goto, setjmp, inline asm, bit-field layout,
variadic forwarding, and C UB the checker traps on). 0 xfail.

## Running

```
sh ext-tests/gcc-torture/run.sh          # this area
sh ext-tests/gcc-torture/run.sh -v       # captured output on failure
```