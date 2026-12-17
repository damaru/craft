// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr66187.c
// tags: portable c99 needs-libc gcc-ext
// c-note: globals a/e/b/f are renamed ga/ge/gb/gf and whole main
// c-note: is in unsafe; the mid-block declaration of g becomes a
// c-note: sequenced local gv1; short values are promoted to i32
// c-note: as in C; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 1;
var ge: i32 = -1;
var gb: c_short = 0;
var gf: c_short = 0;
fn main() -> i32 {
    unsafe {
        gf = ge as c_short;
        var gv1: i32 = if ((gb as i32) < 0) { 0 } else { ((gf as i32) + (gb as i32)) };
        if (((gv1 & -4) < 0)) {
            ga = 0;
        }
        if (ga != 0) {
            abort();
        }
    }
    return 0;
}
