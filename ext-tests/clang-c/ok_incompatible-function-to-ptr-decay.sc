// source: refs/rust/src/llvm-project/clang/test/Sema/incompatible-function-to-ptr-decay.c
// tags: sema
// review: ok
// c-note: upstream (-fexperimental-overflow-behavior-types -verify,
// Issue 182534) expects errors for bar(foo) where foo decays to a
// function pointer passed to __global int* (address-space change) and
// baz(val) where __ob_trap int val[10] decays to __ob_wrap int*
// (overflow-behavior mismatch). Address spaces and overflow-behavior
// qualifiers have no SafeC spelling, ptr params do not lower (integers
// used instead), and foo-with-no-prototype becomes () -> i32. Both
// calls keep their shape with plain i32 handle params: bar(h: i32)
// called with a fn handle 0 (foo decay folded to 0), baz(h: i32)
// called with an array-decay handle 0 over a [10]i32 local. main is
// added (C has none) and calls a, which exercises both shapes.
fn foo() -> i32 { return 0; }

fn bar(h: i32) -> i32 { return h; }

fn baz(h: i32) -> i32 { return h; }

fn a() -> i32 {
    var r1: i32 = bar(0);
    var val: [10]i32 = [0, ..];
    var r2: i32 = baz(0);
    if (val[0] != 0) { return 1; }
    return r1 + r2;
}

fn main() -> i32 {
    if (a() != 0) { return 1; }
    return 0;
}
