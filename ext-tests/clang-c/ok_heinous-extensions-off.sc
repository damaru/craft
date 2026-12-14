// source: refs/rust/src/llvm-project/clang/test/Sema/heinous-extensions-off.c
// tags: sema
// review: ok
// c-note: upstream (-verify) is two expected-errors in foo (PR3788,
// PR3794): inline asm with a cast used as an lvalue operand,
// `asm("nop" : : "m"((int)(a)))` and `asm("nop" : "=r"((unsigned)a))`.
// SafeC has no inline assembly, so both asm statements drop entirely
// and foo keeps its `int a;` local (zero-initialised) with no operand
// use; the cast shapes survive only as plain assignments a2/a3
// (mixed int arithmetic would be E300, so the (unsigned)a cast becomes
// `a as c_uint` as its own typed local then read back as i32, never
// mixed in one expression). Added main for run mode (upstream has
// none) calling foo and returning 0.
fn foo() -> i32 {
    var a: i32 = 0;
    var a2: i32 = a;
    var a3u: c_uint = a as c_uint;
    var a3: i32 = a3u as i32;
    return a2 + a3;
}

fn main() -> i32 {
    if (foo() != 0) { return 1; }
    return 0;
}
