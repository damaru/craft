// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr103288-1.c
// tags: portable c89
// c-note: the nested ternaries are sequenced through temps; the
// c-note: parameterless C declarator becomes () -> void.
var ui_5: i32 = 0;
var func_14_uli_8: c_long = 0;
fn func_14() -> void {
    var ul: c_long = 0;
    var uiv: i32 = 0;
    unsafe {
        ul = func_14_uli_8;
        uiv = ui_5;
    }
    var t: i32 = 0;
    if (ul != (0 as c_long)) {
        t = 60;
    } else {
        t = uiv;
    }
    var u: i32 = 0;
    if (t != 0) {
        u = 5;
    } else {
        u = 0;
    }
    unsafe {
        ui_5 = ui_5 & u;
    }
}
