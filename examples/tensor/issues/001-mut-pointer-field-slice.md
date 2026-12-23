# 001: `p: ^T` cannot take a mutable slice of a field, but can write it directly

- **Component**: compiler / borrow checker / diagnostics
- **Severity**: medium (ergonomics + confusing rule; workaround is easy once known)
- **Observed with**: `compiler/build/craft` on current working tree
- **Repro**: `001-fail-plain.craft` (fails), `001-ok.craft` (passes)

## Summary

Given a mutable pointer/borrow parameter `p: ^P`, passing a mutable slice of
its field to another function fails:

```craft
fn write(s: ^[]f32) -> void { s[0] = 9.0; }

fn bad(p: ^P) -> void {
    write(^p.v[..]);   // E003
}
```

Exact diagnostic:

```text
examples/tensor/issues/001-fail-plain.craft:13:15: error: E003: cannot take a mutable view of an immutable place
```

However:

- `fn f(p: ^P) { p.v[0] = 1.0; }` compiles and runs.
- `fn f(var p: ^P) { write(^p.v[..]); }` compiles and runs.
- `fn f(var p: mut(P)) { write(^p.v[..]); }` compiles and runs.

The spec (§4.2) says `^T` is type sugar for `mut(_, T)`, so `p: ^P` and
`p: mut(P)` name the same pointee borrow type. The difference here is the
binding's mutability (`var`), not the pointee mode. It is surprising because:

1. direct writes to `p.v[0]` are accepted through the non-`var` `p: ^P`, and
2. the error says the *place* is immutable rather than saying the binding must
   be `var` to form an exclusive slice view.

## Expected behavior

Either `write(^p.v[..])` should be accepted for `p: ^P` (consistent with the
fact that `p` already carries exclusive access and direct indexed writes
work), or the diagnostic should explain that the parameter binding must be
`var` (`var p: ^P`) and show the fix.

## Suggested diagnostic

```text
E003: cannot take an exclusive view of a field through immutable binding `p`;
hint: declare the parameter as `var p: ^P` (or `var p: mut(P)`)
```

## Notes

This was hit while porting `refs/llm.c` backward kernels to Craft: helper
functions taking `grads: ^Params` needed either `var grads: ^Params` or
`var grads: mut(Params)` to pass `^grads.wte[..]` to kernels. The final
`llm-train.craft` uses `var ...: mut(...)` for those parameters.

## Resolution

Fixed: `tc_place_mutable` in `compiler/src/sema/autoderef.c` now treats an
exclusive view (`mut(a, T)`) as a mutable root place, matching the borrow and
receiver checks. A field reached through `p: ^P` / `p: mut(P)` is therefore an
exclusive-capable place, and `^p.v[..]` is accepted without a `var` binding.
Regression test: `compiler/tests/index/ok_range_mut_through_mut_field.craft`.
