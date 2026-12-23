# 002: `Vec(T)` uses `.len()`, slices/`str` use `.len`; `Vec.len` produces E200

- **Component**: standard library (`std/vec`) / diagnostics / docs
- **Severity**: low (usability; clear error once learned)
- **Observed with**: `compiler/build/craft` on current working tree
- **Repro**: `002-fail.craft` (fails), `002-ok.craft` (passes)

## Summary

`Vec(T)` exposes `len()` as a method, while slices (`[]T`) and `str` expose
`.len` as a property. Writing `v.len` on a `Vec` gives:

```text
002-fail.craft:7:23: error: E200: type 'Vec(u8)' has no field 'len'
```

Inside `std/vec.craft` and `std/os.craft` a reader sees both forms in the same
codebase (`s.len` on `str`, `bytes.len()` on `Vec`, `args.len()` on `Args`).
Porting C code (where every buffer has `.len`/`.size`) hits E200 frequently,
especially in tokenizer/model loaders that hold `Vec(u8)` and take slices of
it.

## Suggested improvement

- Accept field-style `.len` on `Vec(T)` (and `Args`, `String`, etc.) as sugar
  for `.len()`, or
- keep the distinction but when `x.len` fails on a type with a `len()`
  method, emit: `type 'Vec(u8)' has no field 'len'; use .len()`.

The second option is enough to avoid confusion at low implementation cost.

## Resolution

Fixed with the diagnostic option: when a field access finds no field but the
type has a method of that name, E200 now reads
`type 'Vec(u8)' has no field 'len'; use .len()`. Implemented in
`report_no_field_access` (`compiler/src/sema/strukt.c`). Regression test:
`compiler/tests/methods/err_field_is_method.craft`.
