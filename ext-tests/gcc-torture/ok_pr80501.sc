// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr80501.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; __CHAR_BIT__ - 1 is resolved to 7; the
// c-note: sizeof guard in main is resolved by hand (false here); global
// c-note: v is read inside unsafe.
var v: c_schar = 0 as c_schar;
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32) -> c_schar {
    return (x << y) as c_schar;
}
fn bar() -> i32 {
    unsafe {
        var fv: c_schar = foo(((v >= 0 as c_schar) as i32), 7);
        return ((fv >= (1 as c_schar)) as i32);
    }
}
fn main() -> i32 {
    if (bar() != 0) {
        abort();
    }
    return 0;
}
