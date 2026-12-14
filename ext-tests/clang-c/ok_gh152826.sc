// source: refs/rust/src/llvm-project/clang/test/Sema/gh152826.c
// tags: sema c2y
// review: fixed added main, the file did not link
// c-note: expected-no-diagnostics upstream. The C test declares functions whose
// parameter types use the C2y `[*]` unspecified-size array bound and _Countof
// of a parameter, checking that the bound of an earlier parameter can be
// computed. SafeC has no `[*]` bound, no _Countof and no VLA parameters
// (E300/E511), and ptr cannot point at an array type, so the array parameters
// become ptr i32 (with a [5]c_char inner block flattened) and the dependent
// `int b[_Countof(*a)]` becomes a plain i32, keeping the same functions.
fn gh152826(a: ptr i32, x: ptr i32) -> void {
}

fn more_likely_in_practice(size_one: c_ulong, a: ptr i32, b: i32) -> void {
}

fn f(x: ptr i32, q: i32) -> void {
}

fn main() -> i32 {
    return 0;
}
