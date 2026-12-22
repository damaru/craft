// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/941014-2.c
// tags: portable c89
// c-note: K&R definition normalised (n is a var i32 parameter
// c-note: because while (n--) assigns to it; ppt, xrot are i32). while
// c-note: (n--) is sequenced as a break test then n -= 1. The mixed
// c-note: & ^ | expression is parenthesised at C precedence (&, then
// c-note: ^, then |) through tshift/bshift/xx/yy locals; dereferences
// c-note: of pSrc/pSrcLine/pDst are inside unsafe.
fn f(var n: i32, ppt: i32, xrot: i32) -> void {
    var tileWidth: i32 = 0;
    var nlwSrc: i32 = 0;
    var srcx: i32 = 0;
    var v3: i32 = 0;
    var v4: i32 = 0;
    var ca1: c_ulong = 0;
    var cx1: c_ulong = 0;
    var ca2: c_ulong = 0;
    var cx2: c_ulong = 0;
    var pSrcLine: ptr c_ulong = null;
    var pDst: ptr c_ulong = null;
    var pSrc: ptr c_ulong = null;
    var b: c_ulong = 0;
    var tmp: c_ulong = 0;
    var tileEndMask: c_ulong = 0;
    var v1: i32 = 0;
    var v2: i32 = 0;
    var tileEndPart: i32 = 0;
    var needFirst: i32 = 0;
    tileEndPart = 0;
    v1 = tileEndPart << 5;
    v2 = 32 - v1;
    while (true) {
        if (n == 0) {
            break;
        }
        n -= 1;
        srcx = (ppt - xrot) % tileWidth;
        if (srcx < 0) {
            if (needFirst != 0) {
                if (nlwSrc == 1) {
                    tmp = b;
                    if (tileEndPart != 0) {
                        unsafe {
                            b = (((*pSrc) & tileEndMask) | ((*pSrcLine) >> v1));
                        }
                    }
                }
            }
        }
        if (tileEndPart != 0) {
            b = ((tmp << v1) | (b >> v2));
        }
        if (v4 != 32) {
            unsafe {
                var tshift: c_ulong = tmp << v3;
                var bshift: c_ulong = b >> v4;
                var xx: c_ulong = tshift | ((bshift & ca1) ^ cx1);
                var yy: c_ulong = (((tshift | bshift) & ca2) ^ cx2);
                *pDst = (((*pDst) & xx) ^ yy);
            }
        }
        unsafe {
            *pDst = ((*pDst) & tmp);
        }
    }
}
