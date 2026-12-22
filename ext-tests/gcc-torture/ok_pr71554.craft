// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr71554.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped;
// c-note: __builtin_mul_overflow(x, y, &r) is rewritten as an
// c-note: i64 product range check; -__INT_MAX__ - 1 is spelled
// c-note: (0 - 2147483647) - 1.
extern "C" {
    fn abort() -> void;
}
var v: i32 = 0;
fn bar() -> void {
    unsafe {
        v += 1;
    }
}
fn foo(x: c_uint) -> void {
    var y: i32 = ((0 - 2147483647) - 1) / 2;
    var prod: i64 = (x as i64) * (y as i64);
    var lim: i64 = 2147483647;
    if (prod > lim || prod < ((0 as i64) - lim - 1)) {
        bar();
    }
}
fn main() -> i32 {
    unsafe {
        foo(2);
        if (v != 0) {
            abort();
        }
        return 0;
    }
}
