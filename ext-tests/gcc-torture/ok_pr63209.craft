// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr63209.c
// tags: portable c99 gcc-ext
// c-note: static is dropped; the noinline attribute is dropped; the
// c-note: large unsigned constants 0xff7a7a7a/0xff7b7b7b are composed
// c-note: byte-wise in c_uint (literals above 65535 are rejected in
// c-note: c_uint contexts); top[0]/top[1] go through a local pointer
// c-note: copy indexed in unsafe.
fn sub_fn(a: i32, b: i32) -> i32 {
    return b - a;
}
fn select_fn(a: c_uint, b: c_uint, c: c_uint) -> c_uint {
    var pa: i32 = sub_fn(((a >> (8 as c_uint)) & (255 as c_uint)) as i32, ((b >> (8 as c_uint)) & (255 as c_uint)) as i32);
    var pb: i32 = sub_fn(((a >> (0 as c_uint)) & (255 as c_uint)) as i32, ((b >> (0 as c_uint)) & (255 as c_uint)) as i32);
    var diff: i32 = pa + pb;
    return if (diff <= 0) { a } else { b };
}
fn predictor(left: c_uint, top: ptr c_uint) -> c_uint {
    var tp: ptr c_uint = top;
    var t0: c_uint = 0 as c_uint;
    var t1: c_uint = 0 as c_uint;
    unsafe {
        t0 = tp[0];
        t1 = tp[1];
    }
    return select_fn(t1, left, t0);
}
fn main() -> i32 {
    var topv: c_uint = ((255 as c_uint) << (24 as c_uint)) | ((122 as c_uint) << (16 as c_uint)) | ((122 as c_uint) << (8 as c_uint)) | (122 as c_uint);
    var carr: [2]c_uint = [topv, topv];
    var leftv: c_uint = ((255 as c_uint) << (24 as c_uint)) | ((123 as c_uint) << (16 as c_uint)) | ((123 as c_uint) << (8 as c_uint)) | (123 as c_uint);
    var pred: c_uint = predictor(leftv, (&carr[0]) as ptr c_uint);
    if (pred == leftv) {
        return 0;
    }
    return 1;
}
