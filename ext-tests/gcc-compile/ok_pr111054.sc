// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr111054.c
// tags: portable c89
// c-note: var globals are read and written inside unsafe via locals.
var p: ptr void = null;
var q: ptr void = null;
var i: i32 = 0;
var j: i32 = 0;
fn foo() -> void {
    unsafe {
        i = 0;
    }
    while (true) {
        var live: bool = false;
        unsafe {
            live = i < 20;
        }
        if (!live) {
            break;
        }
        var lt: bool = false;
        unsafe {
            lt = i < j;
        }
        if (lt) {
            unsafe {
                p = q;
            }
        }
        unsafe {
            i += 1;
        }
    }
}
