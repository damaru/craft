// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23476.c
// tags: portable c89 gcc-ext
// c-note: static inline is dropped. The var global t is read inside
// c-note: unsafe into a local. 0x7FFFFFFF is spelled in decimal.
var t: i32 = 0;
extern "C" {
    fn h(a: i32) -> i32;
}
fn f(i: i32) -> i32 {
    var tt: i32 = i;
    var tv: i32 = 0;
    unsafe {
        tv = t;
    }
    var a: bool = i < tv;
    if (a) {
        return h(tv);
    }
    return 9;
}
fn g() -> i32 {
    return f(2147483647);
}
