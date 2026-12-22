// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr101642.c
// tags: portable c89 gcc-ext
// c-note: __builtin_bswap16 is rewritten as explicit byte swapping
// c-note: of the low 16 bits. The GNU ?: omitted-operand form in
// c-note: foo is expanded to an if.
var x: i32 = 0;
fn foo() -> c_ushort {
    var xv: i32 = 0;
    unsafe {
        xv = x;
    }
    var lo: c_uint = (xv as c_uint) & (65535 as c_uint);
    var swapped: c_uint = ((lo & (255 as c_uint)) << 8) | ((lo >> 8) & (255 as c_uint));
    var result: c_ushort = swapped as c_ushort;
    if (result != (0 as c_ushort)) {
        return result;
    }
    return (0 as c_ushort);
}
fn bar(x: i32, y: i32) -> i32 {
    var loa: c_uint = (x as c_uint) & (65535 as c_uint);
    var swa: c_uint = ((loa & (255 as c_uint)) << 8) | ((loa >> 8) & (255 as c_uint));
    var a_v: c_ushort = swa as c_ushort;
    var lob: c_uint = (y as c_uint) & (65535 as c_uint);
    var swb: c_uint = ((lob & (255 as c_uint)) << 8) | ((lob >> 8) & (255 as c_uint));
    var b_v: c_ushort = swb as c_ushort;
    var eqb: bool = a_v == b_v;
    return eqb as i32;
}
