// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr109040.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the GCC vector_size(32) unsigned short typedef V (16
// c-note: lanes) is rewritten as the scalar array [16]c_ushort;
// c-note: only lane 0 of the comparison result is observed, so
// c-note: it is computed directly (6 > (2124 & m[0]) gives the
// c-note: all-ones lane). The globals a/b/c/d become var globals
// c-note: read in unsafe; *ret is written through a local ptr
// c-note: copy in unsafe.
var a_g: c_ushort = 0 as c_ushort;
var b_g: c_ushort = 0 as c_ushort;
var c_g: c_ushort = 0 as c_ushort;
var d_g: c_ushort = 0 as c_ushort;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(m: [16]c_ushort, ret: ptr c_ushort) -> void {
    var v0: c_ushort = 0 as c_ushort;
    if (6 > (((2124 as c_ushort) & m[0]) as i32)) {
        v0 = (0 as c_ushort) - 1;
    }
    var sum: i32 = v0 as i32;
    var av: c_ushort = 0 as c_ushort;
    var bv: c_ushort = 0 as c_ushort;
    var cv: c_ushort = 0 as c_ushort;
    var dv: c_ushort = 0 as c_ushort;
    unsafe {
        av = a_g;
        bv = b_g;
        cv = c_g;
        dv = d_g;
    }
    sum = sum + (av as i32) + (bv as i32) + (cv as i32) + (dv as i32);
    var rp: ptr c_ushort = ret;
    unsafe {
        *rp = sum as c_ushort;
    }
}
fn main() -> i32 {
    var x: c_ushort = 0 as c_ushort;
    var m: [16]c_ushort = [0, 15, ..];
    foo_fn(m, (&x) as ptr c_ushort);
    if (x != ((0 as c_ushort) - 1)) {
        abort();
    }
    return 0;
}
