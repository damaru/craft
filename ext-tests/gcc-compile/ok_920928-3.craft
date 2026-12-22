// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920928-3.c
// tags: portable c89
// c-note: the function-local typedef struct FILE is moved to file
// c-note: scope and renamed file_s (file is a prelude name). The
// c-note: static xchr likewise becomes a file-scope var. j and
// c-note: for_end are uninitialised in C and zeroed. The do-while is
// c-note: rewritten as a loop with the j++<10 test sequenced after
// c-note: the body; the store through b[1].p is inside unsafe.
struct file_s {
    p: ptr c_uchar
}
var xchr: [2]c_uchar = [0, 0];
fn f(phaseone: i32) -> void {
    var b: [2]file_s = [file_s { p: null }, file_s { p: null }];
    var j: i32 = 0;
    var for_end: i32 = 0;
    if (phaseone != 0) {
        if (j <= for_end) {
            while (true) {
                unsafe {
                    var bp: ptr c_uchar = b[1].p;
                    *bp = xchr[j];
                }
                var old_j: i32 = j;
                j += 1;
                if (old_j < 10) {
                } else {
                    break;
                }
            }
        }
    }
}
