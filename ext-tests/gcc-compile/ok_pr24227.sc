// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr24227.c
// tags: portable c89
// c-note: struct buffer is incomplete in C; given a dummy field.
// c-note: The parameter buffer is renamed bufv (it would shadow
// c-note: the struct tag).
// c-note: The comma expression (0, cast) discards the 0. The int to
// c-note: pointer casts are sequenced inside unsafe. The missing
// c-note: return on the fall-through path becomes return 0.
struct buffer {
    x: i32
}
fn Fdisplay_buffer(bufv: i32) -> i32 {
    var r: i32 = 0;
    unsafe {
        var p1: ptr buffer = (bufv as c_uint) as ptr buffer;
        var p2: ptr buffer = ((bufv & 1) as c_uint) as ptr buffer;
        if (p1 == p2) {
            r = 1;
        }
    }
    return r;
}
