# clang-c — clang/test C conformance picks ported to SafeC

Source: `refs/rust/src/llvm-project/clang/test`. Directories mined:

- `C/` (147) — WG14 conformance tests: `C99` (19), `C11` (16), `C23`
  (37), `C2y` (48), `drs` (27). Named after WG14 N-numbers/DRs; carry
  `-verify` runs with `expected-error`/`expected-warning` annotations.
- `Parser` (114) — parse-level diagnostics.
- `Sema` (1163) — type/semantic diagnostics.

Deferred: `CodeGen` (5770, LLVM IR expectations) until `safec build`
and IR-level checking land.

## Contract

Same as `../c-tests`: C-equivalent SafeC subset, `mode` = check. Clang's
`expected-error {{...}}` / `expected-warning {{...}}` comments map onto
`// expect:` / `// warn:` header directives (diagnostic id plus optional
`line`/`col`); RUN lines with `-std=c99|c11|c23` become `// tags:`
entries and, where the flags matter, `// flags:` directives.

## Layout

```
mode        area mode (check)
run.sh      driver: compiler/tests/run.sh over this area only
README.md   this file
```

## Status

0 cases yet. First batch per `../survey.md`: `C/C99/n448.c`,
`C/drs/dr011.c`, `C/C23/n2322.c`, `Sema/2009-07-17-VoidParameter.c`.

## Running

```
sh ext-tests/clang-c/run.sh
```