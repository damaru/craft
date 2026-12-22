// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr126747.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attribute is dropped and __builtin_abort becomes
// c-note: abort. The volatile qualifier on c is dropped; its elements
// c-note: are read inside unsafe (file-scope var). The bool result of
// c-note: (r / x != y) becomes an explicit 0/1 i32.
extern "C" {
    fn abort() -> void;
}
var carr: [2]i32 = [0, 0];
fn foo(x: c_uint, y: c_uint) -> i32 {
    var r: c_uint = x * y;
    var t: i32 = 0;
    var c0: i32 = 0;
    unsafe { c0 = carr[0]; }
    if (c0 != 0) {
        var u1: i32 = 0;
        if (x != 0) {
            if (r / x != y) { u1 = 1; }
        }
        t += u1;
    }
    var c1: i32 = 0;
    unsafe { c1 = carr[1]; }
    if (c1 != 0) {
        var u2: i32 = 0;
        if (x != 0) {
            if (r / x != y) { u2 = 1; }
        }
        t += u2;
    }
    return t;
}
fn main() -> i32 {
    unsafe {
        carr[0] = 1;
        carr[1] = 1;
    }
    if (foo(1, 1) != 0) { abort(); }
    return 0;
}
