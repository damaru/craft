// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr20539-1.c
// tags: portable c99
// c-note: The compound bitwise/logical condition is sequenced through
// c-note: c_longlong/i32 temps (every operand is a single bit or the
// c-note: 4-bit field, so values are preserved); (char) casts become
// c_char casts and t = 0ULL becomes plain 0. Globals are in unsafe.
var l7_en: c_char = 0;
var l6_data_Z_0th: c_longlong = 0;
var t: i32 = 0;
fn f() -> void {
    var x: c_longlong = 0;
    unsafe {
        x = l6_data_Z_0th;
    }
    var a1: c_longlong = (x >> 1) & 1;
    var ac: c_char = a1 as c_char;
    var b1: c_longlong = x & 1;
    var c1: c_longlong = (x >> 35) & 15;
    var cc: c_char = c1 as c_char;
    var eq14: bool = (cc as i32) == 14;
    var ne14: i32 = (!eq14) as i32;
    var bor: i32 = (b1 as i32) | ne14;
    var condv: i32 = (ac as i32) & bor;
    if (condv != 0) {
        unsafe {
            t = 0;
        }
    }
}
