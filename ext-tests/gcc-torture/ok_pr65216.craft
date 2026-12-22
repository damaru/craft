// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65216.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b/e/c/d are renamed ga/gb/ge/gc_/gd and the
// c-note: whole main body is in unsafe; volatile c/d are dropped;
// c-note: local f is renamed floc; loops over globals become
// c-note: while loops; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 62;
var gc_: i32 = 0;
var gd: i32 = 0;
var ge: i32 = 0;
fn main() -> i32 {
    unsafe {
        var floc: i32 = 0;
        ga = 0;
        while (ga < 2) {
            gb = gb & ((8 ^ floc) & 1);
            ge = 0;
            while (ge < 6) {
                if (gc_ != 0) {
                    floc = gd;
                }
                ge += 1;
            }
            ga += 1;
        }
        if (gb != 0) {
            abort();
        }
    }
    return 0;
}
