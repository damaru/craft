// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68185.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b/d/e/f/o/u/w/z are renamed ga/gb/gd/ge/gf/
// c-note: go/gu/gw/gz and shorts c/q/t are gc_s/gq/gt; whole main
// c-note: is in unsafe; loops over globals become while loops;
// c-note: the mid-block int h is sequenced through a local;
// c-note: uninitialised char g is zero-initialised; the
// c-note: g && (q = 1) short-circuit assignment is sequenced;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gd: i32 = 1;
var ge: i32 = 0;
var gf: i32 = 0;
var go: i32 = 0;
var gu: i32 = 0;
var gw: i32 = 1;
var gz: i32 = 0;
var gc_s: c_short = 0;
var gq: c_short = 0;
var gt: c_short = 0;
fn main() -> i32 {
    unsafe {
        var g: c_char = 0 as c_char;
        while (gd != 0) {
            while (go != 0) {
                gc_s = gb as c_short;
                var hv: i32 = go;
                hv = gz;
                go = hv;
                while (gu != 0) {
                    while (ga != 0) {
                    }
                    gu += 1;
                }
            }
            if (((gt as i32) < 1)) {
                g = gw as c_char;
            }
            gf = g as i32;
            if ((g != (0 as c_char))) {
                gq = 1 as c_short;
            }
            gd -= 1;
        }
        if (gq != (1 as c_short)) {
            abort();
        }
    }
    return 0;
}
