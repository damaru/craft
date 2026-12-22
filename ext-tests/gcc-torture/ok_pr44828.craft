// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44828.c
// tags: portable c89 needs-libc needs-cpp
// c-note: signed char arguments and the product are converted
// c-note: explicitly with as (C truncates to signed char on return);
// c-note: a is a var global read inside unsafe.
var a: i32 = 0x105F61CA;
extern "C" {
    fn abort() -> void;
}
fn foo(si1: c_schar, si2: c_schar) -> c_schar {
    return (((si1 as i32) * (si2 as i32)) as c_schar);
}
fn main() -> i32 {
    var b: i32 = 0x0332F5C8;
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    if ((foo(b as c_schar, av as c_schar) as i32) > 0) {
        abort();
    }
    return 0;
}
