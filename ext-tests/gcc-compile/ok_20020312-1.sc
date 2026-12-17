// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020312-1.c
// tags: portable c99 gcc-ext
// c-note: the empty-template asm ("" : "=r" (r) : "0" (x)) in bar is
// c-note: dropped; the tied input leaves r = x, so the result is
// c-note: (x as c_ulong) >> 31. The GNU statement expression assigning
// c-note: y->c is sequenced through zt (z = 1). foo falls off the end
// c-note: in C; a return 0 is added. Field access through x/y is in
// c-note: unsafe.
struct A_s {
    a: c_ulong,
    b: c_uint,
    c: c_uint
}
struct B_s {
    a: c_ulong,
    b: ptr A_s,
    c: i32
}
fn bar(x: c_uint) -> c_uint {
    var r: c_ulong = x as c_ulong;
    return (r >> (31 as c_ulong)) as c_uint;
}
fn foo(x: ptr B_s) -> i32 {
    var y: ptr A_s = null;
    var xc: i32 = 0;
    unsafe {
        y = (*x).b;
        xc = (*x).c;
    }
    var bv: c_uint = bar(xc as c_uint);
    unsafe {
        (*y).b = bv;
    }
    var zt: c_uint = 1;
    var stmtv: c_uint = (zt << (24 as c_uint)) | (zt >> (24 as c_uint));
    unsafe {
        (*y).c = stmtv;
    }
    return 0;
}
