// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060904-1.c
// tags: portable c89
// c-note: the do-while becomes while (true) with the loop-exit
// c-note: test sequenced at the end of the body (after the
// c-note: offset_next store, as in C).
struct chunk_s {
    size: c_uint,
    offset_next: i32
}
type chunk_t = chunk_s;
fn foo(first: ptr chunk_s) -> void {
    var cur: ptr chunk_s = null;
    var first0: ptr c_char = null;
    while (true) {
        unsafe {
            first0 = first as ptr c_char;
            cur = (first0 + (*first).offset_next) as ptr chunk_s;
            var back: ptr chunk_s = (first0 + (*cur).offset_next) as ptr chunk_s;
            if (back != first) {
                return;
            }
            (*first).offset_next = 0;
            if ((*cur).size == 0) {
                break;
            }
        }
    }
}
