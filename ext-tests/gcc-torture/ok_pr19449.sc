// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr19449.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_choose_expr with __builtin_constant_p is rewritten:
// c-note: y is a non-constant global and x is a parameter, so
// c-note: !__builtin_constant_p(...) is true in both uses, the first
// c-note: operand (3) is taken, and the y++ operand is not evaluated.
// c-note: Hence z is the const 3 and foo always returns 3.
extern "C" {
    fn abort() -> void;
}
var y: i32 = 0;
const z: i32 = 3;
fn foo(x: i32) -> i32 {
    return 3;
}
fn main() -> i32 {
    var yv: i32 = 0;
    unsafe { yv = y; }
    if (yv != 0 || z != 3 || foo(4) != 3) { abort(); }
    return 0;
}
