// source: refs/rust/src/llvm-project/clang/test/Sema/uninit-det-order.c
// tags: sema
// review: ok
// c-note: upstream is a FileCheck -Wuninitialized test: pr14901(a) reads
// uninitialised b then c, expecting warnings in declaration order (b at
// 5:8 first, then c at 6:8) with notes pointing at 4:9/4:12. SafeC locals
// need a value and has no uninitialized-use diagnostic, so b/c are
// zero-initialised i32 locals and pr14901 returns the order-sensitive
// checksum b*10+c (0/0 here) instead of assigning to the parameter
// (assigning to a param is E003). fn main added for run mode: it calls
// pr14901(0) and checks the folded result.
fn pr14901(a: i32) -> i32 {
    var b: i32 = 0;
    var c: i32 = 0;
    var a2: i32 = a;
    a2 = b;
    a2 = c;
    var r: i32 = a2 + b * 10 + c;
    if (r != 0) { return 1; }
    return 0;
}
fn main() -> i32 {
    if (pr14901(0) != 0) { return 1; }
    return 0;
}
