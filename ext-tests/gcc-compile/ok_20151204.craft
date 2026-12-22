// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20151204.c
// tags: portable c99 needs-libc
// c-note: __SIZE_TYPE__ size_t becomes usize directly. strcmp comes
// c-note: from cinclude string.h; memchr/strncpy are extern "C"
// c-note: declarations with the source signatures. target[0] is set to
// c-note: 'A' after a zero fill (the C "A" initializer). The empty
// c-note: inner if body is kept as an empty block.
use sl = cinclude("string.h");
extern "C" {
    fn memchr(s: ptr const void, c: c_int, n: usize) -> ptr void;
    fn strncpy(dst: ptr c_char, src: ptr const c_char, n: usize) -> ptr c_char;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var target: [32753]c_char = [0, ..];
    var buffer: [32753]c_char = [0, ..];
    target[0] = 'A' as c_char;
    var x: ptr c_char = (&buffer[0]) as ptr c_char;
    var sc: i32 = (sl.strcmp((&target[0]) as ptr const c_char, "A")) as i32;
    var mc: ptr void = memchr((&target[0]) as ptr const void, 'A' as c_int, 0);
    if ((sc != 0) || (mc != null)) {
        var sn: ptr c_char = strncpy(x, "", 4);
        if (sn != x) {
        }
    }
    return 0;
}
