// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr120677.c
// tags: portable c89 needs-libc
// c-note: switch becomes match with an or-pattern; the xor constant
// c-note: 20000000 is built as 2000 * 10000 in c_uint (large literal
// c-note: range); the var globals b/a/e are mirrored with unsafe
// c-note: read/write-back at the same points.
extern "C" {
    fn abort() -> void;
}
var ga: c_uint = 0;
var gb: i32 = 0;
var ge: i32 = 0;
fn foo(d: i32) -> i32 {
    match (d) {
        0 | 2 => {
            return 0;
        }
        default => {
            return 1;
        }
    }
}
fn main() -> i32 {
    var mask: c_uint = (2000 as c_uint) * (10000 as c_uint);
    var bv: i32 = 0;
    unsafe {
        gb = 8;
        bv = gb;
    }
    while (bv != 0) {
        var av: c_uint = 0;
        unsafe {
            av = ga;
        }
        if ((av & (1 as c_uint)) != 0) {
            av = (av >> 1) ^ mask;
        } else {
            av = av >> 1;
        }
        unsafe {
            ga = av;
        }
        bv -= 1;
        unsafe {
            gb = bv;
        }
    }
    var ev: i32 = foo(0);
    var ev2: i32 = 0;
    var av2: c_uint = 0;
    unsafe {
        ge = ev;
        ev2 = ge;
        av2 = ga;
    }
    if (ev2 != 0 || av2 != (0 as c_uint)) {
        abort();
    }
    return 0;
}
