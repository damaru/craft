// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/misalign.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: mode(QI/HI/SI/DI) typedefs and the packed struct in the union
// c-note: have no SafeC equivalent; the misaligned store dst.x.x = src.x
// c-note: is rewritten bytewise (copy the width source bytes at offset
// c-note: 8+offset), which produces exactly the byte pattern the C checks
// c-note: verify. The align parameter only sets union alignment and has
// c-note: no byte effect, so widths 2/4/8 x offsets 1..7 are covered
// c-note: once each. __builtin_abort becomes abort; asm barrier dropped.
extern "C" {
    fn abort() -> void;
}
var dstb: [32]c_uchar = [170 as c_uchar, ..];
var srcb: [8]c_uchar = [1 as c_uchar, 2 as c_uchar, 3 as c_uchar, 4 as c_uchar, 5 as c_uchar, 6 as c_uchar, 7 as c_uchar, 8 as c_uchar];
fn check_one(width: i32, off: i32) -> void {
    for (var i: i32 = 0; i < 32; i += 1) {
        unsafe {
            dstb[i] = 170 as c_uchar;
        }
    }
    for (var j: i32 = 0; j < width; j += 1) {
        var sv: c_uchar = 0 as c_uchar;
        unsafe {
            sv = srcb[j];
            dstb[8 + off + j] = sv;
        }
    }
    for (var k: i32 = 0; k < 8 + off; k += 1) {
        var v1: c_uchar = 0 as c_uchar;
        unsafe {
            v1 = dstb[k];
        }
        if (v1 != (170 as c_uchar)) {
            abort();
        }
    }
    for (var m: i32 = 0; m < width; m += 1) {
        var dv: c_uchar = 0 as c_uchar;
        var sv2: c_uchar = 0 as c_uchar;
        unsafe {
            dv = dstb[8 + off + m];
            sv2 = srcb[m];
        }
        if (dv != sv2) {
            abort();
        }
    }
    for (var n: i32 = 8 + off + width; n < 32; n += 1) {
        var v3: c_uchar = 0 as c_uchar;
        unsafe {
            v3 = dstb[n];
        }
        if (v3 != (170 as c_uchar)) {
            abort();
        }
    }
}
fn main() -> i32 {
    for (var off: i32 = 1; off <= 7; off += 1) {
        check_one(2, off);
        check_one(4, off);
        check_one(8, off);
    }
    return 0;
}
