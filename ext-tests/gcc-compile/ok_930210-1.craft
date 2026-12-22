// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930210-1.c
// tags: portable c89
// c-note: the do-while becomes while (true) with a break on
// c-note: c2 == 0 at the end; while (c1--) and *p++ post uses are
// c-note: sequenced through saved values. Uninitialized pointers
// c-note: are null-initialized; all dereferences and steps are
// c-note: inside unsafe.
fn f() -> void {
    var c1: c_char = 0;
    var c2: c_char = 0;
    var p1: ptr c_char = null;
    var p2: ptr c_char = null;
    while (true) {
        unsafe {
            c1 = *p1;
            p1 = p1 + 1;
            c2 = c1;
        }
        while (true) {
            var cv: c_char = c1;
            c1 = ((c1 as i32) - 1) as c_char;
            if (cv == (0 as c_char)) {
                break;
            }
            unsafe {
                var tv: c_char = *p1;
                *p2 = tv;
                p1 = p1 + 1;
                p2 = p2 + 1;
            }
        }
        if (c2 == (0 as c_char)) {
            break;
        }
    }
}
