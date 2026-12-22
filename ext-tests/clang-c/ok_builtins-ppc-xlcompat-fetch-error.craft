// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-xlcompat-fetch-error.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -verify (pwr8, powerpc64 AIX): both calls are
// expected warnings (passing volatile unsigned int*/unsigned long* to a
// volatile int*/long* parameter converts between pointers to integer
// types with different sign). An ok_ test must check clean while keeping
// the shape, so pointers do not lower and every pointer becomes an i32
// handle (descriptor): __fetch_and_add(a, b) takes (i32, i32) -> i32 and
// __fetch_and_addlp likewise, the &a arguments become the i32 value 0,
// the volatile and unsigned spellings are dropped (the upstream unsigned
// locals become i32), and the signedness mismatch is normalised away.
// Function names and argument counts are kept. main is added and calls
// both test functions (the C test has none).
fn __fetch_and_add(a: i32, b: i32) -> i32 { return a + b; }

fn __fetch_and_addlp(a: i32, b: i32) -> i32 { return a + b; }

fn test_builtin_ppc_fetch_and_add2() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    return __fetch_and_add(a, b);
}

fn test_builtin_ppc_fetch_and_addlp() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    return __fetch_and_addlp(a, b);
}

fn main() -> i32 {
    var r: i32 = test_builtin_ppc_fetch_and_add2();
    var s: i32 = test_builtin_ppc_fetch_and_addlp();
    if (r == 0) { return 0; }
    return 1;
}
