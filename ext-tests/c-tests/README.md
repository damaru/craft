# c-tests — the c-testsuite ported to Craft

`refs/c-testsuite` is a database of small C programs with a plain runner.
This area holds the Craft translation of every program in its
`tests/single-exec` suite (220 of them), one `ok_NNNNN.craft` per `NNNNN.c`, and
drives them through the repository's conformance runner.

The point is to exercise the front end and, once `craft build` lands, the C
back end, with C-level programs: arithmetic, control flow, structs, unions,
enums, arrays, casts, globals and raw pointers. Translations stay inside the
C-equivalent subset of Craft — no borrow checker, no generics, no requirements,
no `own`/`gc`, no `Option`/`Result`. `../TRANSLATION.md` is the normative
contract for how each C form maps to Craft and which directives a file may
carry.

## Layout

```
mode                area mode (check; becomes run when craft build covers the area)
run.sh              driver: compiler/tests/run.sh over this area
TRANSLATION.md      contract: ../TRANSLATION.md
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
`craft check` reports no errors for the translation. Failures are recorded in
the files themselves:

* `// xfail:` — translated, but the compiler cannot accept it yet. Both gap
  classes are listed in `../TRANSLATION.md` under "Known gaps": checker-level
  (`unsafe` blocks, `goto`) and emitter-level (pointer dereference,
  `sizeof`, `bool` locals, `char` casts, and the rest). Program output checks
  (`// run:`) are inert until the area's mode is `run`.
* `// skip:` — the C program has no Craft equivalent: it leans on C undefined
  behaviour that Craft traps on, or on a preprocessor construct with no
  counterpart.

Drop an `xfail:` as soon as its gap closes; the runner turns such a test into
an `XPASS` failure, which is how the suite stays honest about the gaps it
claims.
