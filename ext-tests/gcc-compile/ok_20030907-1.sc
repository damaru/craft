// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030907-1.c
// tags: portable c89
// c-note: the (unsigned)(&x) cast is sequenced in unsafe; the
// c-note: -1 << 8 mask is built as all-ones shifted in c_uint;
// c-note: only the first array element is initialised in C, the
// c-note: second is zero-filled here.
struct gdt_s {
    a: c_uint,
    b: c_uint,
    c: c_uint,
    d: c_uint,
    e: c_uint,
    f: c_uint
}
var xg: i32 = 0;
fn f() -> void {
    var addr: c_uint = 0;
    unsafe {
        addr = ((&xg) as ptr c_uint) as c_uint;
    }
    var maskall: c_uint = 0;
    maskall = maskall - 1;
    var bval: c_uint = (addr << (24 as c_uint)) & (maskall << (8 as c_uint));
    var gdt_table: [2]gdt_s = [gdt_s { a: 0, b: bval }, gdt_s {}];
}
