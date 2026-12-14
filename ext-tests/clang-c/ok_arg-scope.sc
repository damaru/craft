// source: refs/rust/src/llvm-project/clang/test/Sema/arg-scope.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream. The C test only checks that a
// parameter's array extent may name an earlier parameter (int x[sizeof b],
// int A[i]). SafeC array lengths must be compile-time constants (E300/E511),
// so the array parameters become []i32 slices, keeping "array parameter of
// runtime extent" without the VLA length.
fn aa(b: i32, x: []i32) -> void {
    if (x[0] == b) { }
}

fn foo(i: i32, A: []i32) -> void {
    if (A[0] == i) { }
}

fn main() -> i32 {
    return 0;
}
