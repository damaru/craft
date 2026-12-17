// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56899.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped
// c-note: and the size #if resolves to the taken branch. The unsigned
// c-note: negations -214748365U / -1932735285U are written as
// c-note: (0 as c_uint) - m and an i32 literal converted to c_uint;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn f1(v: i32) -> void {
    var x: i32 = -214748365 * (v - 1);
    if (x != -1932735285) {
        abort();
    }
}
fn f2(v: i32) -> void {
    var x: i32 = 214748365 * (v + 1);
    if (x != -1932735285) {
        abort();
    }
}
fn f3(v: c_uint) -> void {
    var m: c_uint = (214748365 as i32) as c_uint;
    var x: c_uint = ((0 as c_uint) - m) * (v - (1 as c_uint));
    var e: c_uint = (-1932735285 as i32) as c_uint;
    if (x != e) {
        abort();
    }
}
fn f4(v: c_uint) -> void {
    var m: c_uint = (214748365 as i32) as c_uint;
    var x: c_uint = m * (v + (1 as c_uint));
    var e: c_uint = (-1932735285 as i32) as c_uint;
    if (x != e) {
        abort();
    }
}
fn main() -> i32 {
    f1(10);
    f2(-10);
    f3(10 as c_uint);
    var neg10u: c_uint = (0 as c_uint) - ((10 as i32) as c_uint);
    f4(neg10u);
    return 0;
}
