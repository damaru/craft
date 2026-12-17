// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32571.c
// tags: portable c89 gcc-ext
// c-note: struct mthca_fmr is only used through pointers (cast
// c-note: target and unmap parameters); defined here as an empty
// c-note: struct. The GNU statement-expression container_of steps
// c-note: (char *)list_ptr - 8 are sequenced inside unsafe; 8 is
// c-note: offsetof(list_head in ib_fmr) (the leading int *device).
struct list_head {
    next: ptr list_head,
    prev: ptr list_head
}
struct ib_fmr {
    device: ptr i32,
    list: list_head
}
struct mthca_fmr {
}
extern "C" {
    fn mthca_is_memfree() -> i32;
    fn mthca_arbel_fmr_unmap(fmr: ptr mthca_fmr) -> void;
    fn mthca_tavor_fmr_unmap(fmr: ptr mthca_fmr) -> void;
}
fn to_mfmr(ibmr: ptr ib_fmr) -> ptr mthca_fmr {
    unsafe {
        var b: ptr c_char = ibmr as ptr c_char;
        return b as ptr mthca_fmr;
    }
}
fn mthca_unmap_fmr(fmr_list: ptr list_head) -> void {
    var fmr: ptr ib_fmr = null;
    if (mthca_is_memfree() != 0) {
        unsafe {
            var lp: ptr list_head = (*fmr_list).next;
            var bp: ptr c_char = lp as ptr c_char;
            var bp2: ptr c_char = bp - (8 as usize);
            fmr = bp2 as ptr ib_fmr;
        }
        while (true) {
            var done: bool = false;
            unsafe {
                done = ((&((*fmr).list)) as ptr list_head) == fmr_list;
            }
            if (done) {
                break;
            }
            mthca_arbel_fmr_unmap(to_mfmr(fmr));
            unsafe {
                var lp2: ptr list_head = (*fmr).list.next;
                var bp3: ptr c_char = lp2 as ptr c_char;
                var bp4: ptr c_char = bp3 - (8 as usize);
                fmr = bp4 as ptr ib_fmr;
            }
        }
    } else {
        unsafe {
            var lp3: ptr list_head = (*fmr_list).next;
            var bp5: ptr c_char = lp3 as ptr c_char;
            var bp6: ptr c_char = bp5 - (8 as usize);
            fmr = bp6 as ptr ib_fmr;
        }
        while (true) {
            var done2: bool = false;
            unsafe {
                done2 = ((&((*fmr).list)) as ptr list_head) == fmr_list;
            }
            if (done2) {
                break;
            }
            mthca_tavor_fmr_unmap(to_mfmr(fmr));
            unsafe {
                var lp4: ptr list_head = (*fmr).list.next;
                var bp7: ptr c_char = lp4 as ptr c_char;
                var bp8: ptr c_char = bp7 - (8 as usize);
                fmr = bp8 as ptr ib_fmr;
            }
        }
    }
}
