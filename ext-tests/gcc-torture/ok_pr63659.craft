// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr63659.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals a/b/c/d/e/f/g/h/i are renamed
// c-note: ga/gb/gc_/gd_ptr/ge/gf/gg/gh/gi, the pointer d = &b is
// c-note: built in main, and the whole main body is in unsafe; the
// c-note: for loops over globals become while loops; the ternary
// c-note: k % l is sequenced as if/else so the zero case is safe;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
var gc_: i32 = 0;
var gd_ptr: ptr i32 = null;
var ge: c_uchar = 0;
var gf: c_char = 0;
var gg: i32 = 0;
var gh: i32 = 0;
var gi: i32 = 0;
fn main() -> i32 {
    unsafe {
        gd_ptr = (&gb) as ptr i32;
        while (ga != 0) {
            ga = 0;
            while (ga != 0) {
                while (gc_ != 0) {
                    gc_ += 1;
                }
                ga += 1;
            }
            if (gi != 0) {
                break;
            }
        }
        var j: c_char = gc_ as c_char;
        var k: c_char = -1 as c_char;
        var l: c_char = 0;
        l = ((j as i32) >> gh) as c_char;
        gg = l as i32;
        if ((l == (0 as c_char))) {
            gf = k;
        } else {
            gf = (((k as i32) % (l as i32)) as c_char);
        }
        ge = gf as c_uchar;
        var dp: ptr i32 = gd_ptr;
        *dp = ge as i32;
        if (gb != 255) {
            abort();
        }
    }
    return 0;
}
