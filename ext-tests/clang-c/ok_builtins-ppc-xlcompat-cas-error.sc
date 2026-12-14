// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-xlcompat-cas-error.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify (pwr8, powerpc64 AIX): both calls are
// expected errors (incompatible pointer types: __compare_and_swap takes
// int* but gets long*, __compare_and_swaplp takes long* but gets int*).
// An ok_ test must check clean while keeping the shape, so pointers do
// not lower and every pointer becomes an i32 handle (descriptor):
// __compare_and_swap(a, b, c) takes (i32, i32, i32) -> i32 and
// __compare_and_swaplp likewise, the &a/&b arguments become the i32
// values 0/0, the volatile int/long distinction is dropped, and the
// mismatched operand types are normalised so each call passes matching
// i32 operands (the upstream second `long`/`int` local becomes i32).
// Function names, argument counts and the long locals b/c are kept.
// main is added and calls both test functions (the C test has none).
fn __compare_and_swap(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

fn __compare_and_swaplp(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

fn test_builtin_ppc_compare_and_swap() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    return __compare_and_swap(a, b, c);
}

fn test_builtin_ppc_compare_and_swaplp() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var c: i32 = 0;
    return __compare_and_swaplp(a, b, c);
}

fn main() -> i32 {
    var r: i32 = test_builtin_ppc_compare_and_swap();
    var s: i32 = test_builtin_ppc_compare_and_swaplp();
    if (r == 0) { return 0; }
    return 1;
}
