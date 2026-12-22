// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59101.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the constant 4102790424LL is held in a c_longlong
// c-note: local (a cast suffix on it would be E313). The
// c-note: ((~a & mask) > 0) | 6 expression converts the
// c-note: comparison to an i32 0/1 before the bitwise or. The
// c-note: noinline/noclone attributes are dropped and
// c-note: __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
fn foo(a: i32) -> i32 {
    var mask: c_longlong = 4102790424;
    var av: c_longlong = ((~a) as c_longlong) & mask;
    var gt: i32 = if (av > (0 as c_longlong)) { 1 } else { 0 };
    return gt | 6;
}
fn main() -> i32 {
    if (foo(0) != 7) {
        abort();
    }
    return 0;
}
