// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20180915-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_unreachable in the default arm becomes an empty
// c-note: arm. The undeclared f() is an extern "C" declaration. The
// c-note: global a (c_long) is read inside unsafe; c is a var
// c-note: parameter because the switch assigns it.
var a: c_long = 0;
extern "C" {
    fn f() -> void;
}
fn g(b: i32, var c: i32, d: i32) -> void {
    match (b) {
        42 | 29 | 48 | 40 | 32 => { c = 2; }
        0 => { c = 1; }
        default => { }
    }
    var av: c_long = 0;
    unsafe {
        av = a;
    }
    if (d != 0 || av != 0) {
        f();
    }
    if (c == 1) {
        f();
    }
}
