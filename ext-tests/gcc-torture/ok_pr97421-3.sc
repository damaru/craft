// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97421-3.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the unused int h = (long)g cast is dropped; loop counters
// c-note: a/b/c mirror the globals locally (g[0] = a = 0 is sequenced
// c-note: as both assigned 0) and are written back at the end of e.
// c-note: The C fall-off-the-end of main becomes return 0.
var a_g: i32 = 0;
var b_g: i32 = 0;
var c_g: i32 = 0;
var d_g: c_short = 0 as c_short;
extern "C" {
    fn abort() -> void;
}
fn e_fn() -> void {
    var av: i32 = 0;
    var bv: i32 = 0;
    var cv: i32 = 0;
    var dv: c_short = 0 as c_short;
    unsafe {
        av = a_g;
        bv = b_g;
        cv = c_g;
        dv = d_g;
    }
    for (var fv: c_uint = 0 as c_uint; fv <= (2 as c_uint); fv += 1) {
        var garr: [1]i32 = [0];
        cv = 0;
        while (cv < 10) {
            garr[0] = 0;
            av = 0;
            cv += 1;
        }
        while (av <= 2) {
            bv = dv as i32;
            av += 1;
        }
    }
    unsafe {
        a_g = av;
        b_g = bv;
        c_g = cv;
    }
}
fn main() -> i32 {
    e_fn();
    var av2: i32 = 0;
    unsafe {
        av2 = a_g;
    }
    if (av2 != 3) {
        abort();
    }
    return 0;
}
