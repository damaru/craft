// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25860.c
// tags: portable c89 gcc-ext
// c-note: the const attribute on the extern declaration is dropped.
// c-note: Note = &gg->i is formed inside unsafe; the loop condition
// c-note: calls GSM_RingNoteGetFullDuration(*Note) each iteration,
// c-note: sequenced with a break. Unused i/length are kept zeroed.
struct g {
    i: i32
}
struct f {
    i: g
}
extern "C" {
    fn GSM_RingNoteGetFullDuration(gv: g) -> c_long;
}
fn savewav(gg: ptr f) -> void {
    var Note: ptr g = null;
    var i: c_long = 0;
    var length: c_long = 0;
    unsafe {
        Note = (&((*gg).i)) as ptr g;
    }
    for (var j: c_long = 0; ; j += 1) {
        var dur: c_long = 0;
        unsafe {
            dur = GSM_RingNoteGetFullDuration(*Note);
        }
        if (j >= dur) {
            break;
        }
    }
}
