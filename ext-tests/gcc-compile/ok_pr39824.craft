// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39824.c
// tags: portable c89
// c-note: the double/unsigned char byte punning through pointers is
// c-note: inside unsafe; the mask array is a const global read there.
// c-note: sizeof(double) becomes sizeof(f64) cast to c_uint.
const internalEndianMagic: f64 = 7.949928895127363e-275;
const ieee_754_mantissa_mask: [8]c_uchar = [0, 15, 255, 255, 255, 255, 255, 255];
fn trio_isnan(number: f64) -> i32 {
    var has_mantissa: i32 = 0;
    for (var i: c_uint = 0; i < (sizeof(f64) as c_uint); i += 1) {
        unsafe {
            var np: ptr c_uchar = (&number) as ptr void as ptr c_uchar;
            var mp: ptr c_uchar = (&internalEndianMagic) as ptr void as ptr c_uchar;
            var idx: usize = (7 - (i as i32)) as usize;
            var cur: c_uchar = np[idx];
            var mval: c_uchar = ieee_754_mantissa_mask[i as usize];
            has_mantissa = has_mantissa | ((cur as i32) & (mval as i32));
        }
    }
    return has_mantissa;
}
fn xmlXPathEqualNodeSetFloat(nodeNr: i32, v: f64) -> void {
    for (var i2: i32 = 0; i2 < nodeNr; i2 += 1) {
        if (trio_isnan(v) == 0) {
            break;
        }
    }
}
