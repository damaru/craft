// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44858.c
// tags: portable c99 needs-libc gcc-ext
// c-note: c &= (comparison) is sequenced as c = c & (bool as i32);
// c-note: the (a != 0) | c term is built with an explicit bool to
// c-note: i32 cast; var globals a and b are accessed inside unsafe.
var a: i32 = 3;
var b: i32 = 1;
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32) -> c_longlong {
    return (x / y) as c_longlong;
}
fn bar() -> i32 {
    var c: i32 = 2;
    var t: bool = false;
    unsafe {
        t = foo(1, b) > (b as c_longlong);
        c = c & (t as i32);
        b = (((a != 0) as i32) | c);
    }
    return c;
}
fn main() -> i32 {
    var r: i32 = bar();
    if (r != 0) {
        abort();
    }
    unsafe {
        if (b != 1) {
            abort();
        }
    }
    return 0;
}
