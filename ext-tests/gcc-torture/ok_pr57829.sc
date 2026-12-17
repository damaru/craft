// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57829.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: sizeof(int)*__CHAR_BIT__ and sizeof(long)*__CHAR_BIT__
// c-note: are folded to the shift counts 31 and 63. The noinline
// c-note: attributes are dropped and __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
fn f1(k: i32) -> i32 {
    return (2 as i32) | ((k - 1) >> 31);
}
fn f2(k: c_long) -> c_long {
    return (2 as c_long) | ((k - (1 as c_long)) >> 63);
}
fn f3(k: i32) -> i32 {
    var kk: i32 = k & 63;
    return (4 as i32) | ((kk + 2) >> 5);
}
fn main() -> i32 {
    if (f1(1) != 2 || f2(1) != (2 as c_long) || f3(63) != 6 || f3(1) != 4) {
        abort();
    }
    return 0;
}
