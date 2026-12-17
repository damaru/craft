// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030125-1.c
// tags: portable c89
// c-note: the assignment-in-condition loop test is sequenced; the
// c-note: global count is read and written inside unsafe.
var count: i32 = 0;
fn func(valp: ptr i32) -> i32 {
    var val: i32 = 0;
    var locked: i32 = 0;
    while (true) {
        unsafe {
            val = *valp;
        }
        if (val == 0) {
            break;
        }
        var cv: i32 = 0;
        unsafe {
            cv = count;
        }
        if (cv != 0) {
            if (cv != 0) {
                locked = 1;
            } else {
                locked = 1;
            }
            if (locked == 0) {
                continue;
            }
        }
        var cv2: i32 = 0;
        unsafe {
            cv2 = count;
        }
        if (cv2 == 0) {
            unsafe {
                count = count - 1;
            }
        }
        break;
    }
    return val;
}
