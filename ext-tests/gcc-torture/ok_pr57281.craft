// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57281.c
// tags: portable c89 needs-libc
// c-note: globals a/b/d/e/c/g/f are renamed ga/gb/gd/ge/gc_g/gg/gf.
// c-note: e = &d and g = &c cannot be item-level initializers
// c-note: (borrowing a var global), so ge/gg start null and are set
// c-note: inside unsafe in main. volatile on f is dropped. The loop
// c-note: over gb and the assignment expression *g = b are sequenced
// c-note: inside unsafe; (int)f is a plain read statement.
var ga: i32 = 1;
var gb: i32 = 0;
var gd: i32 = 0;
var ge: ptr i32 = null;
var gc_g: c_longlong = 0 as c_longlong;
var gg: ptr c_longlong = null;
var gf: c_longlong = 0 as c_longlong;
extern "C" {
    fn abort() -> void;
}
fn foo(h: i32) -> i32 {
    var j: c_longlong = 0 as c_longlong;
    unsafe {
        var gp: ptr c_longlong = gg;
        j = gb as c_longlong;
        *gp = j;
    }
    if (h == 0) {
        return j as i32;
    }
    return 0;
}
fn main() -> i32 {
    var h: i32 = 0;
    unsafe {
        ge = (&gd) as ptr i32;
        gg = (&gc_g) as ptr c_longlong;
        h = ga;
    }
    unsafe {
        while (gb != -20) {
            gf;
            *ge = 0;
            *ge = foo(h);
            gb = gb - 1;
        }
    }
    return 0;
}
