// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-assume-aligned.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (x86_64 SIZE_T_64 and i386
// runs, plus the new constant interpreter): most calls are expected
// warnings/errors (non-power-of-2 alignment, non-constant alignment,
// wrong argument types, too many args, float alignment, non-pointer
// first arg) and the tail is __attribute__((assume_aligned(...)))
// diagnostics with no SafeC form. An ok_ file must check clean, so
// __builtin_assume_aligned becomes a stub fn(p: i32, align: i32) -> i32
// returning p (ptr params/locals do not lower, so int* becomes an i32
// handle and a[i] reads become the handle value 0; assigning to a param
// is E003, so results are returned instead); every expected-error form
// normalises to a well-formed call with alignment 32 (the 3-arg forms
// drop the extra offset arg, test8's variable j becomes 32, test13's
// float 2*2.0 becomes 32, test5's unsigned* offset becomes handle 0,
// test16's function-pointer arg val becomes handle 0); the 1ULL<<31 /
// 1ULL<<32 SIZE_T_64-only tests are kept with the clamped alignment
// 32 (a 1<<63 i32 shift would trap); test15's int arr[3] becomes a
// plain local array and its element read is the handle. The
// assume_aligned attribute declaration tail is dropped (no attributes
// in SafeC); only the callable shapes test1..test16 are kept. fn main()
// is added (C has none) and returns 0.
fn builtin_assume_aligned(p: i32, align: i32) -> i32 { return p; }

fn val(x: i32) -> i32 { return x; }

fn test1(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test2(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test3(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test4(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test5(a: i32, b: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test6(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test7(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test8(a: i32, j: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test9(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test10(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test11(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test12(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test13(a: i32) -> i32 { return builtin_assume_aligned(a, 32); }
fn test14(a: i32, b: i32) -> i32 { return builtin_assume_aligned(a, 32); }

fn test15(b: i32) -> i32 {
    var arr: [3]i32 = [1, 2, 3];
    var r: i32 = builtin_assume_aligned(arr[0], 32);
    return r;
}

fn test16(b: i32) -> i32 { return builtin_assume_aligned(0, 32); }

fn main() -> i32 {
    var n: i32 = 0;
    n += test1(0);
    n += test2(0);
    n += test3(0);
    n += test4(0);
    n += test5(0, 0);
    n += test6(0);
    n += test7(0);
    n += test8(0, 0);
    n += test9(0);
    n += test10(0);
    n += test11(0);
    n += test12(0);
    n += test13(0);
    n += test14(0, 0);
    n += test15(0);
    n += test16(0);
    n += val(0);
    if (n != 1) { return 1; }
    return 0;
}
