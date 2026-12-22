// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58978.c
// tags: portable c89 gcc-ext
// c-note: __builtin_unreachable() in the default arm is dropped
// c-note: (the arm becomes empty); the switch becomes a match
// c-note: with the shared break-only cases combined.
fn foo(x: i32) -> i32 {
    match (x) {
        0 | 1 | 9 => { }
        default => { }
    }
    return x;
}
