# c-tests — the c-testsuite ported to SafeC

`refs/c-testsuite` is a database of small C programs with a plain runner.
This area holds the SafeC translation of every program in its
`tests/single-exec` suite (220 of them), one `ok_NNNNN.sc` per `NNNNN.c`, and
drives them through the repository's conformance runner.

The point is to exercise the front end and, once `safec build` lands, the C
back end, with C-level programs: arithmetic, control flow, structs, unions,
enums, arrays, casts, globals and raw pointers. Translations stay inside the
C-equivalent subset of SafeC — no borrow checker, no generics, no requirements,
no `own`/`gc`, no `Option`/`Result`. `TRANSLATION.md` is the normative
contract for how each C form maps to SafeC and which directives a file may
carry.

## Layout

```
mode                area mode (check; becomes run when safec build lands)
run.sh              driver: compiler/tests/run.sh over this area
TRANSLATION.md      C -> SafeC translation contract
ok_NNNNN.sc         translation of refs/c-testsuite/tests/single-exec/NNNNN.c
```

## Running

```
sh ext-tests/c-tests/run.sh                     # whole area
sh ext-tests/c-tests/run.sh -j 8                # parallel
sh ext-tests/c-tests/run.sh -v                  # show captured output on failure
sh ext-tests/c-tests/run.sh c-tests/ok_00017    # one test
```

Result lines are `PASS|FAIL|SKIP|XFAIL|XPASS c-tests/ok_NNNNN`, then the
`conformance:` summary; the exit status is 0 unless a test failed or XPASSed.

## Status

`check` mode is the only stage that runs today, so a test passes when
`safec check` reports no errors for the translation. Failures are recorded in
the files themselves:

* `// xfail:` — translated, but the compiler has a gap. The gaps are listed at
  the end of `TRANSLATION.md`: `unsafe` blocks (and with them every pointer
  dereference and address-of cast), foreign calls, and `goto`/labels, all of
  which report `E399`. Program output checks (`// run:`) are inert until the
  area's mode is `run`.
* `// skip:` — the C program has no SafeC equivalent: it leans on C undefined
  behaviour that SafeC traps on, or on a preprocessor construct with no
  counterpart.

Drop an `xfail:` as soon as its gap closes; the runner turns such a test into
an `XPASS` failure, which is how the suite stays honest about the gaps it
claims.
