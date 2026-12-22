// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr62151.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals are renamed ga/gb/gc_/gd/ge/gf/gg/gh/gi and fn1's
// c-note: whole body is in unsafe; for(;;) becomes while(true);
// c-note: the ternary and the bitwise mask are parenthesised at each
// c-note: level; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: c_short = 0;
var gc_: i32 = 0;
var gd: i32 = 0;
var ge: i32 = 0;
var gf: i32 = 0;
var gg: i32 = 0;
var gh: i32 = 0;
var gi: i32 = 0;
fn fn1() -> i32 {
    unsafe {
        gb = 0 as c_short;
        while (true) {
            var j: [2]i32 = [0, ..];
            j[gf as usize] = 0;
            if (gh != 0) {
                gd = 0;
            } else {
                while (gf != 0) {
                    gf += 1;
                }
                ga = 0;
                while (ga < 1) {
                    while (true) {
                        var bv: i32 = gb as i32;
                        var condv: i32 = bv & ((bv ^ 1) & 83647);
                        gi = if (condv != 0) { bv } else { bv - 1 };
                        gg = gi;
                        ge = j[0];
                        if (gc_ != 0) {
                            break;
                        }
                        return 0;
                    }
                    ga += 1;
                }
            }
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        fn1();
        if (gg != -1) {
            abort();
        }
    }
    return 0;
}
