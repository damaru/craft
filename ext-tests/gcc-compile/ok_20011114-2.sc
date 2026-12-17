// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011114-2.c
// tags: portable c89
// c-note: bar is an extern "C" declaration; its forward declaration is
// c-note: dropped in favor of the extern block. The int arguments are
// c-note: converted to c_ulong with as; field reads are in unsafe.
struct D {
    c: i32,
    d: i32,
    e: i32,
    f: i32,
    g: i32
}
extern "C" {
    fn bar(a: c_ulong, b: c_ulong) -> void;
}
fn foo(y: ptr D) -> void {
    var x: i32 = 0;
    var yf: i32 = 0;
    var yg: i32 = 0;
    var yc: i32 = 0;
    var yd: i32 = 0;
    var ye: i32 = 0;
    unsafe {
        yf = (*y).f;
        yg = (*y).g;
        yc = (*y).c;
        yd = (*y).d;
        ye = (*y).e;
    }
    if (yf == 0) {
        x |= 1;
    }
    if (yg == 0) {
        x |= 2;
    }
    var a1: c_ulong = ((x as c_ulong) << (16 as c_ulong)) | ((yc as c_ulong) & (65535 as c_ulong));
    var a2: c_ulong = ((yd as c_ulong) << (16 as c_ulong)) | ((ye as c_ulong) & (65535 as c_ulong));
    bar(a1, a2);
}
