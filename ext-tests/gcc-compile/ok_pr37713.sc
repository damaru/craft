// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37713.c
// tags: portable c89
// c-note: sizeof(formats) folds to 7; &dtd as ptr void and the
// c-note: element writes are inside unsafe.
extern "C" {
    fn sdp_seq_alloc(p: ptr ptr void) -> void;
}
fn add_opush() -> void {
    var formats: [7]c_uchar = [1, 2, 3, 4, 5, 6, 255];
    var dtds: [7]ptr void = [null, ..];
    var i: c_uint = 0;
    var dtd: c_uchar = 8;
    while (i < (7 as c_uint)) {
        unsafe { dtds[i as usize] = (&dtd) as ptr void; }
        i += 1;
    }
    sdp_seq_alloc((&dtds[0]) as ptr ptr void);
}
