// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000420-1.c
// tags: portable c89
// c-note: K&R parameter normalized. The ternary on pedantic becomes an
// c-note: explicit keep flag; *p is held in cur so field access is
// c-note: (*cur).f. (&(*cur).next) is the C &((*p)->next).
struct z_candidate {
    next: ptr z_candidate,
    viable: i32
}
var pedantic: i32 = 0;
fn splice_viable(cands: ptr z_candidate) -> ptr z_candidate {
    var p: ptr ptr z_candidate = null;
    var ped: i32 = 0;
    unsafe {
        p = (&cands) as ptr ptr z_candidate;
        ped = pedantic;
    }
    while (true) {
        var cur: ptr z_candidate = null;
        var done: bool = false;
        unsafe {
            cur = *p;
            if (cur == null) {
                done = true;
            }
        }
        if (done) {
            break;
        }
        var keep: bool = false;
        unsafe {
            keep = ((*cur).viable == 1);
            if (ped == 0) {
                keep = (*cur).viable != 0;
            }
        }
        if (keep) {
            unsafe {
                p = (&(*cur).next) as ptr ptr z_candidate;
            }
        } else {
            unsafe {
                *p = (*cur).next;
            }
        }
    }
    return cands;
}
