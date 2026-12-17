// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68381.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped;
// c-note: __builtin_mul_overflow(x, y, &r) is rewritten as an i64
// c-note: product range check before conversion back to i32.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ushort, y: c_ushort) -> i32 {
    var prod: i64 = (x as i64) * (y as i64);
    var lim: i64 = 2147483647;
    if (prod > lim || prod < ((0 as i64) - lim - 1)) {
        abort();
    }
    return prod as i32;
}
fn main() -> i32 {
    var x: i32 = 1;
    var y: i32 = 2;
    if (foo(x as c_ushort, y as c_ushort) != x * y) {
        abort();
    }
    return 0;
}
