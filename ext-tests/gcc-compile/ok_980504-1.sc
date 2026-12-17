// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980504-1.c
// tags: portable c89
// c-note: the dg skip line is dropped. The interleaved K&R parameter
// c-note: declarations (pointer OUTP, pointer* srcimg, register int
// c-note: width, int sline, and the two band pointers, declared at
// c-note: file scope between the header and body) are normalised to
// c-note: typed SafeC parameters; register is dropped. Typedefs are
// c-note: expanded (pointer is ptr void, BytePixel is c_uchar).
// c-note: Uninitialised locals are zero. Pointer field reads and the
// c-note: ptrIn/ptrJn indexing are inside unsafe.
type pGeomDefPtr = ptr geom_elem;
type mpGeometryBandPtr = ptr mpgeombanddef;
type pointer_t = ptr void;
struct geom_elem {
    coeffs: [6]f64
}
struct mpgeombanddef {
    yOut: i32,
    in_width: i32
}
fn BiGL_B(OUTP: pointer_t, srcimg: ptr pointer_t, width: i32, sline: i32, pedpvt: pGeomDefPtr, pvtband: mpGeometryBandPtr) -> void {
    var s: f32 = 0.0;
    var t: f32 = 0.0;
    var st: f32 = 0.0;
    var isrcline: i32 = 0;
    var isrcpix: i32 = 0;
    var srcwidth: i32 = 0;
    var val: c_uchar = 0 as c_uchar;
    var ptrIn: ptr c_uchar = null;
    var ptrJn: ptr c_uchar = null;
    var a: f64 = 0.0;
    var c: f64 = 0.0;
    var srcpix: f64 = 0.0;
    var srcline: f64 = 0.0;
    unsafe {
        srcwidth = (*pvtband).in_width - 1;
        a = (*pedpvt).coeffs[0];
        c = (*pedpvt).coeffs[2];
        srcpix = (a * 0.0) + (((*pedpvt).coeffs[1]) * (((*pvtband).yOut as f64) + 0.0)) + ((*pedpvt).coeffs[4]);
        srcline = (c * 0.0) + (((*pedpvt).coeffs[3]) * (((*pvtband).yOut as f64) + 0.0)) + ((*pedpvt).coeffs[5]);
    }
    if ((isrcpix >= 0) && (isrcpix < srcwidth)) {
        unsafe {
            val = (((((ptrIn[isrcpix] as f32) * (1.0 - s - t + st)) + ((ptrIn[isrcpix + 1] as f32) * (s - st))) + ((ptrJn[isrcpix] as f32) * (t - st))) + ((ptrJn[isrcpix + 1] as f32) * st) + 0.5) as c_uchar;
        }
    }
}
