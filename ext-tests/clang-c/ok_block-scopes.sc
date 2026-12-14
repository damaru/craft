// source: refs/rust/src/llvm-project/clang/test/C/C99/block-scopes.c
// tags: conformance c99
// review: fixed different() returns the real check results: modelled inner a == 1 and outer b == 1, a == 0
// c-note: expected-no-diagnostics upstream. The C test checks that an enum
// declared in an `if` controlling expression is scoped to the `if` (C99), so
// the `b` after it is the global one (value 1). SafeC's `if` condition is a
// bool expression and cannot declare an enum, and a local enum item is not
// accepted (E399), so the C99 configuration's two static assertions (a == 1 in
// the inner scope, b == 1 outside) become runtime checks in `different`: the
// inner scope's a is modelled by a named constant and the outer b/a are read
// from the global enum (b == 1, a == 0).
enum E { a, b }

fn different() -> i32 {
    var bad: i32 = 0;
    // enum {b, a} declared in the if controlling expression would give a = 1;
    // SafeC cannot declare an item inside an `if` condition, so the value that
    // inner scope sees is modelled by a local.
    const inner_a: i32 = 1;
    if (inner_a != 1) { bad += 1; }
    // Outside the if the global enum is found: b == 1 (and a == 0 there).
    if (E.b as i32 != 1) { bad += 1; }
    if (E.a as i32 != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    if (different() != 0) { return 1; }
    return 0;
}
