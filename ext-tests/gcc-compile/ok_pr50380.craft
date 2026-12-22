// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr50380.c
// tags: portable c89 gcc-ext
// c-note: __builtin_expect is dropped and its condition kept
// c-note: (!!y == y as 0/1 vs y). __noreturn__ on fail is dropped:
// c-note: fail is a plain extern "C" void call. x = !y assigns
// c-note: 0/1 to the c_char global inside unsafe. return 0 is
// c-note: added where foo2 falls off the end in C.
var x: c_char = 0;
extern "C" {
    fn fail() -> void;
}
fn foo(y: c_uchar) -> void {
    var yy: i32 = if (y != (0 as c_uchar)) { 1 } else { 0 };
    if (yy != (y as i32)) {
        fail();
    }
    var xv: c_char = if (y == (0 as c_uchar)) { 1 as c_char } else { 0 as c_char };
    unsafe {
        x = xv;
    }
}
fn foo2(arg: i32) -> i32 {
    var nb: i32 = if (arg == 0) { 1 } else { 0 };
    if (arg != nb) {
        fail();
    }
    if (arg != 0) {
        fail();
    }
    return 0;
}
