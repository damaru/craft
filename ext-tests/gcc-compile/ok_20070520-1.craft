// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070520-1.c
// tags: portable c89
// c-note: uint8_t is spelled c_uchar directly (a u8 alias collides with a
// c-note: prelude name). The extern ff_cropTbl is given var storage;
// c-note: pointer arithmetic and indexing are inside unsafe. src is a
// c-note: var parameter because the body steps it.
var ff_cropTbl: [2304]c_uchar = [0, ..];
fn ff_pred8x8_plane_c(var src: ptr c_uchar, stride: i32) -> void {
    var cm: ptr c_uchar = null;
    var src0: ptr const c_uchar = null;
    var src1: ptr const c_uchar = null;
    var src2: ptr const c_uchar = null;
    var a: i32 = 0;
    var H: i32 = 0;
    var V: i32 = 0;
    unsafe {
        cm = (&ff_cropTbl[1024 as usize]) as ptr c_uchar;
        src0 = src + (3 - stride);
        src1 = src + ((4 * stride) - 1);
        src2 = src1 - (2 * stride);
        H = (src0[1 as usize] as i32) - (src0[(0 - 1) as usize] as i32);
        V = (src1[0 as usize] as i32) - (src2[0 as usize] as i32);
    }
    for (var k: i32 = 2; k <= 4; k += 1) {
        unsafe {
            src1 = src1 + stride;
            src2 = src2 - stride;
            H = H + k * ((src0[k as usize] as i32) - (src0[(0 - k) as usize] as i32));
            V = V + k * ((src1[0 as usize] as i32) - (src2[0 as usize] as i32));
        }
    }
    H = (17 * H + 16) >> 5;
    V = (17 * V + 16) >> 5;
    unsafe {
        a = 16 * ((src1[0 as usize] as i32) + (src2[8 as usize] as i32) + 1) - 3 * (V + H);
    }
    for (var j: i32 = 8; j > 0; j -= 1) {
        var b: i32 = a;
        a += V;
        unsafe {
            src[0 as usize] = cm[(b >> 5) as usize];
            src[1 as usize] = cm[((b + H) >> 5) as usize];
            src[2 as usize] = cm[((b + (2 * H)) >> 5) as usize];
            src[3 as usize] = cm[((b + (3 * H)) >> 5) as usize];
            src[4 as usize] = cm[((b + (4 * H)) >> 5) as usize];
            src[5 as usize] = cm[((b + (5 * H)) >> 5) as usize];
            src[6 as usize] = cm[((b + (6 * H)) >> 5) as usize];
            src[7 as usize] = cm[((b + (7 * H)) >> 5) as usize];
            src = src + stride;
        }
    }
}
