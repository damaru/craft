// source: refs/rust/src/llvm-project/clang/test/Sema/pointer-subtract-compat.c
// tags: sema
// review: ok
// c-note: upstream is -verify -pedantic: `a` subtracts a `char *` and a
// `const char *` (typedef rchar) and stays silent (compatible types), while
// `f0` subtracts a function pointer from itself (expected GNU-extension
// warning). SafeC local/global ptr and most derefs do not lower, so both
// pointer operands are i32 address handles and the typedef is dropped (const
// on the pointee has no handle equivalent); `a` keeps `return a - b` as
// integer subtraction. `f0`'s `void (*)(void)` parameter becomes an i32
// handle and the function returns its `x` (fp - fp == 0) instead of staying
// void, so the result is observable. Well-formed ok_ file keeps the shape;
// the upstream warning is encoded by the call in main, not emitted.
// fn main added (C has none): checks a(10, 3) == 7 and f0(5) == 0.
fn a(a: i32, b: i32) -> i32 {
    return a - b;
}

fn f0(fp: i32) -> i32 {
    var x: i32 = fp - fp;
    return x;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (a(10, 3) != 7) { bad += 1; }
    if (f0(5) != 0) { bad += 1; }
    return bad;
}
