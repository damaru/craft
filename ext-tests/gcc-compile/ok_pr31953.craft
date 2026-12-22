// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr31953.c
// tags: portable c89
// c-note: the 1-bit field hexedit_mode is a plain i32 field;
// c-note: the ! toggle in the else branch (current value 0)
// c-note: stores 1, read inside unsafe.
struct WView {
    hexedit_mode: i32
}
fn toggle_hexedit_mode(view: ptr WView) -> void {
    var cur: i32 = 0;
    unsafe {
        cur = (*view).hexedit_mode;
    }
    if (cur != 0) {
    } else {
        unsafe {
            (*view).hexedit_mode = 1;
        }
    }
}
