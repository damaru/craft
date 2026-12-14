// source: refs/rust/src/llvm-project/clang/test/Sema/default1.c
// tags: sema
// review: ok
// c-note: upstream's only line expects an error: C does not support
// default arguments (`void f(int i = 0);`). SafeC has no default
// arguments either, so an ok_ file keeps the declaration shape needed
// by callers as a plain prototype with the default dropped: f takes
// i32 and returns it unchanged, and main supplies 0 explicitly (the
// would-be default). main added; C has none.
fn f(i: i32) -> i32 {
    return i;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f(0) != 0) { bad += 1; }
    if (f(7) != 7) { bad += 1; }
    return bad;
}
