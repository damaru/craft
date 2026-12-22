// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23445.c
// tags: portable c89
// c-note: bhsec->b_data is spelled (*bhsec).b_data, cast to ptr void
// c-note: inside unsafe.
struct buffer_head {
    b_data: ptr c_char
}
extern "C" {
    fn __brelse(bhsec: ptr buffer_head) -> void;
}
fn asfs_deletebnode(bhsec: ptr buffer_head) -> void {
    if (bhsec == null) {
        var bnc2: ptr void = null;
        unsafe {
            bnc2 = (*bhsec).b_data as ptr void;
        }
        if (bnc2 != null) {
            return;
        }
        if (bhsec != null) {
            __brelse(bhsec);
        }
    }
}
