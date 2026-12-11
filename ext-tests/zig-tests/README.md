# zig-tests — zig/test behavior and safety fixtures ported to SafeC

Source: `refs/zig/test`. Directories mined:

- `behavior` (119 `.zig` files + 7 sub-dirs) — runtime-semantics asserts:
  integer truncation/casts, bool semantics, shifts, bit packing, enums,
  unions, defer, error sets.
- `safety` + `errors` (1159 single-file fixtures) — `#zig build-*` blocks
  embedding one `test.zig` plus a `#check exit "0"` or expected-error
  footer; cover overflow, shift overflow, null/misaligned pointers,
  union activity.
- `c` (11) — `std.c` wrappers; cross-checks for the libc externs.

These are Zig→SafeC translations (not C→SafeC), probing language
semantics SafeC shares.

## Contract

Same runner contract as `../c-tests`: `mode` = check, `ok_`/`err_` test
files. Zig fixture footers map onto headers: `#check exit "0"` →
`// exit: 0` plus `// run:` lines; expected-error footers → `// expect:`
diagnostic directives. Each case keeps `// source:`, `// tags:` and
`// c-note:` (here: `// zig-note:` where useful) commentary.

## Layout

```
mode        area mode (check)
run.sh      driver: compiler/tests/run.sh over this area only
README.md   this file
```

## Status

0 cases yet. First batch per `../survey.md`:
`safety/signed_shift_left_overflow`, `behavior/basic.zig` (truncate
cases), `behavior/bool.zig`.

## Running

```
sh ext-tests/zig-tests/run.sh
```