// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr10352-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 1-bit signed bit-field a is rewritten as a plain
// c-note: i32 field; the concrete assignment value (d<0)^3 is 3
// c-note: with d == 0, which truncates to -1 in the 1-bit field,
// c-note: sequenced explicitly below. The anonymous struct
// c-note: becomes BF1 and the globals become var globals; the
// c-note: struct-to-int pointer cast is built in unsafe in main.
struct BF1 {
    a: i32
}
var b_g: BF1 = BF1 { a: 0 };
var c_ptr: ptr i32 = null;
var d_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        c_ptr = (&b_g) as ptr i32;
    }
    var dv0: i32 = 0;
    unsafe {
        dv0 = d_g;
    }
    var av: i32 = (((dv0 < 0) as i32) ^ 3);
    var trunc: i32 = av & 1;
    if (trunc != 0) {
        trunc = 0 - 1;
    }
    var cp: ptr i32 = null;
    unsafe {
        b_g.a = trunc;
        cp = c_ptr;
    }
    var dv: i32 = ((cp != null) && (trunc != 0)) as i32;
    unsafe {
        d_g = dv;
    }
    var dv2: i32 = 0;
    unsafe {
        dv2 = d_g;
    }
    if (dv2 != 1) {
        abort();
    }
    return 0;
}
