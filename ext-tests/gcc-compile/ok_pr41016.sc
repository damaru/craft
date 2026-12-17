// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41016.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_abort becomes abort via cinclude stdlib.h. The
// c-note: start parameter is renamed start_p (start is reserved).
// c-note: _IO_FILE is an empty struct (only pointers to it are used).
use stdh = cinclude("stdlib.h");
struct _IO_FILE {
}
type FILE = _IO_FILE;
fn CompareRNAStructures(ofp: ptr FILE, start_p: i32, L: i32, ss_true: ptr c_char, ss: ptr c_char) -> void {
    var i: i32 = 0;
    var agree: f32 = 0.0;
    var pairs: f32 = 0.0;
    var pairs_true: f32 = 0.0;
    for (i = 0; i < L; i += 1) {
        pairs_true += 1.0;
        agree += 1.0;
    }
    var c1: bool = ((pairs as i32) % 2) != 0;
    var c2: bool = ((pairs_true as i32) % 2) != 0;
    var c3: bool = ((agree as i32) % 2) != 0;
    if (c1 || c2 || c3) {
        stdh.abort();
    }
}
