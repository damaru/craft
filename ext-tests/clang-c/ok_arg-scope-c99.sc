// source: refs/rust/src/llvm-project/clang/test/Sema/arg-scope-c99.c
// tags: sema c99
// review: ok
// c-note: expected-no-diagnostics upstream. The C test only checks that a
// parameter's array extent may name an earlier parameter: bb(int sz, int
// ar[sz][sz]). SafeC array lengths must be compile-time constants (E300/E511),
// but a slice parameter []i32 keeps the "ar is an array parameter of
// non-constant extent" property without the VLA length.
fn bb(sz: i32, ar: []i32) -> void {
    if (ar[0] == sz) { }
}

fn main() -> i32 {
    return 0;
}
