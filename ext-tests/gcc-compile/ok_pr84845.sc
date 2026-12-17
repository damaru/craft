// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84845.c
// tags: portable c89
// c-note: (short)-b is spelled ((-b) as c_short); the 63 & shift counts
// c-note: are computed in i32 and cast to c_ulong (the shift amount type
// c-note: must match the left operand). b <<= c >= 0 shifts by 1 or 0.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: c_ulong = 0;
fn foo() -> void {
    unsafe {
        b = -1;
        var amt: i32 = 0;
        if (c >= 0) {
            amt = 1;
        }
        b = b << amt;
        var s1: i32 = ((-b) as c_short) as i32;
        var amt1: c_ulong = ((63 as i32) & s1) as c_ulong;
        var amt2: c_ulong = ((63 as i32) & (0 - s1)) as c_ulong;
        d = ((d << amt1) | (d >> amt2));
    }
}
