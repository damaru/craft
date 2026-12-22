// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32169.c
// tags: portable c89
// c-note: __memset_generic is declared to return void * but only
// c-note: calls f and falls off; a return null is added. The
// c-note: ternary char argument is sequenced in each branch; the
// c-note: identical if/else branches are kept as written.
// c-note: prepare_startup_playback_urb falls off the end in C;
// c-note: return 0 added. d is zero-initialized.
extern "C" {
    fn f(c: c_char) -> void;
}
fn __memset_generic(c: c_char) -> ptr void {
    f(c);
    return null;
}
fn prepare_startup_playback_urb(b: i32, c: i32) -> i32 {
    var d: c_char = 0 as c_char;
    if (b != 0) {
        var ch: c_char = 0 as c_char;
        if (c == 1) {
            ch = ((128 as c_uchar) as c_char);
        }
        __memset_generic(ch);
    } else {
        var ch2: c_char = 0 as c_char;
        if (c == 1) {
            ch2 = ((128 as c_uchar) as c_char);
        }
        __memset_generic(ch2);
    }
    return 0;
}
