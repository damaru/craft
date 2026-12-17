// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031011-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the MAX/MIN function-like macros become plain fn mx/mn with an
// c-note: if expression, as the ternary in C evaluates each operand once
// c-note: too in these calls.
extern "C" {
    fn abort() -> void;
}
fn mx(x: i32, y: i32) -> i32 {
    return if (x > y) { x } else { y };
}
fn mn(x: i32, y: i32) -> i32 {
    return if (x < y) { x } else { y };
}
fn main() -> i32 {
    var ll_bitsize: i32 = 32;
    var ll_bitpos: i32 = 32;
    var rl_bitsize: i32 = 32;
    var rl_bitpos: i32 = 0;
    var end_bit: i32 = mx(ll_bitpos + ll_bitsize, rl_bitpos + rl_bitsize);
    if (end_bit != 64) {
        abort();
    }
    end_bit = mx(rl_bitpos + rl_bitsize, ll_bitpos + ll_bitsize);
    if (end_bit != 64) {
        abort();
    }
    end_bit = mn(ll_bitpos + ll_bitsize, rl_bitpos + rl_bitsize);
    if (end_bit != 32) {
        abort();
    }
    end_bit = mn(rl_bitpos + rl_bitsize, ll_bitpos + ll_bitsize);
    if (end_bit != 32) {
        abort();
    }
    return 0;
}
