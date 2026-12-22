// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr56571.c
// tags: portable c89 gcc-ext
// c-note: the GNU ?: omitted-operand form is expanded to
// c-note: a ? a : 1. f has no return in C; return 0 is added. The
// c-note: (a % b) && f() expression statement is sequenced (its
// c-note: result is discarded in C). Global a and b are read and
// c-note: written inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
fn f() -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = a;
        bv = b;
    }
    var r: i32 = av % bv;
    if (r != 0) {
        f();
    }
    var av2: i32 = 0;
    unsafe {
        av2 = a;
    }
    var cond: i32 = 1;
    if (av2 != 0) {
        cond = av2;
    }
    var orv: i32 = av2 | cond;
    var t: bool = (orv != 0);
    unsafe {
        a = t as i32;
    }
    return 0;
}
