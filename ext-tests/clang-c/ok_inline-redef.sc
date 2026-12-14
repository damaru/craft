// source: refs/rust/src/llvm-project/clang/test/Sema/inline-redef.c
// tags: sema gnu89 gnu_inline
// review: ok
// c-note: upstream (-verify, gnu89 and default) checks GNU extern-inline
// redefinition: f defined as GNU_INLINE extern inline then plainly (ok,
// same types), then plainly again (expected-error redefinition of 'f'),
// g redefined as static (ok), h redefined with a short parameter
// (expected-error conflicting types). SafeC has no GNU extern-inline
// attribute and no function redefinition, so each name is defined once
// with the first (extern inline) signature, bodies returning the
// argument; the illegal third definition of f and the conflicting
// short-parameter definition of h are dropped and the ok_ file is well
// formed (the task rule for expected-error upstream). The __STDC_VERSION__
// conditional defining GNU_INLINE is resolved away (attribute dropped).
// static on the second g definition has no SafeC item form and is
// dropped. main added (C has none) calling f/g/h with distinct values.
fn f(a: i32) -> i32 {
    return a;
}

fn g(a: i32) -> i32 {
    return a;
}

fn h(a: i32) -> i32 {
    return a;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(1) != 1) { bad += 1; }
    if (g(2) != 2) { bad += 1; }
    if (h(3) != 3) { bad += 1; }
    return bad;
}
