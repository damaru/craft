// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40797.c
// tags: portable c89
// c-note: locals clo/chi/lo/hi are uninitialised in C; zero-initialised
// c-note: here. Reads through pi and writes through po are in unsafe.
struct S {
    x: c_short,
    y: c_short
}
fn bar(ch: c_short, sl: c_short, sr: c_short, tl: c_short, tr: c_short) -> c_short {
    return 0;
}
fn foo(ch: c_short, pi: ptr S, nc: c_short, po: ptr S) -> void {
    var clo: c_short = 0;
    var chi: c_short = 0;
    var lo: c_short = 0;
    var hi: c_short = 0;
    var x1: c_short = 0;
    var x2: c_short = 0;
    var y1: c_short = 0;
    var y2: c_short = 0;
    unsafe {
        x1 = (*(pi + (lo as usize))).x;
        x2 = (*(pi + (hi as usize))).x;
        y1 = (*(pi + (lo as usize))).y;
        y2 = (*(pi + (hi as usize))).y;
    }
    var rx: c_short = bar(ch, clo, chi, x1, x2);
    var ry: c_short = bar(ch, clo, chi, y1, y2);
    unsafe {
        (*po).x = rx;
        (*po).y = ry;
    }
}
