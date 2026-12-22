// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20160802-1.c
// tags: portable c89
// c-note: the for loop is sequenced as a while loop comparing s
// c-note: converted to c_long each iteration. The shift count is a
// c_long value cast to c_ulong for the shift on byte.
fn g(width: c_long, byte: c_ulong) -> c_long {
    var r_hi: c_long = 0;
    var r_lo: c_ulong = 0;
    var s: i32 = 0;
    while (true) {
        if (!((s as c_long) < width)) {
            break;
        }
        var d: c_long = width - (s as c_long) - (8 as c_long);
        if (s < 64) {
            var shamt: c_long = d - (64 as c_long);
            var shifted: c_ulong = byte << (shamt as c_ulong);
            r_hi = r_hi | (shifted as c_long);
        }
        s += 8;
    }
    return (r_lo as c_long) + r_hi;
}
