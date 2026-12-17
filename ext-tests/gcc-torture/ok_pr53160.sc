// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr53160.c
// tags: portable c89 needs-libc
// c-note: volatile qualifiers on b and f are dropped. globals
// c-note: a/c/d/e/g/b/f/h/i are renamed ga/gc_g/gd/ge/gg/gb/gf/gh/gi_g
// c-note: and accessed inside unsafe. (void)b is a plain read of gb
// c-note: discarded as a statement. The for loop over gd is written as
// c-note: a while loop inside one unsafe block.
var ga: i32 = 0;
var gc_g: i32 = 1;
var gd: i32 = 0;
var ge: i32 = 0;
var gg: i32 = 0;
var gb: i32 = 0;
var gf: c_char = 0 as c_char;
var gh: c_long = 0 as c_long;
var gi_g: c_short = 0 as c_short;
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        ge = 0;
        while (ge != 0) {
            ge = ge + 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        if (gg != 0) {
            gb;
        }
    }
    foo();
    unsafe {
        gd = 0;
        while (gd >= 0) {
            var j: c_short = gf as c_short;
            var k: i32 = 0;
            var jv: i32 = if (j != (0 as c_short)) { j as i32 } else { (j as i32) << k };
            gi_g = jv as c_short;
            gd = gd - 1;
        }
        gh = if (gc_g == 0) { 0 as c_long } else { gi_g as c_long };
        ga = gh as i32;
    }
    var av: i32 = 0;
    unsafe {
        av = ga;
    }
    if (av != 0) {
        abort();
    }
    return 0;
}
