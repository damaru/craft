// source: refs/zig/test/behavior/popcount.zig
// tags: portable zig
// c-note: @popCount has no SafeC builtin; modelled by an explicit bit-count loop over c_uint/c_ushort/c_uchar operands (u5/u16/i16/i8 widths via casts), the fixture's scalar cases (0xffffffff->32, 0x1f->5, 0xaa->4, 0xaaaaaaaa->16, -1 i16->16, -120 i8->2). u128 and vector limbs dropped (no SafeC spelling); expect() failures become return 1; popcount loop counts set bits in a c_ulonglong
fn popcount64(v: c_ulonglong) -> c_uint {
    var n: c_ulonglong = v;
    var c: c_uint = 0;
    var one: c_ulonglong = 1;
    while (n != 0) {
        if ((n & one) != 0) {
            c += 1;
        }
        n = n >> 1;
    }
    return c;
}

fn main() -> i32 {
    var x1: c_ulonglong = 4294967295;
    if (popcount64(x1 as c_ulonglong) != 32) {
        return 1;
    }
    var x2: c_uchar = 31;
    if (popcount64(x2 as c_ulonglong) != 5) {
        return 1;
    }
    var x3: c_uint = 170;
    if (popcount64(x3 as c_ulonglong) != 4) {
        return 1;
    }
    var x4: c_ulonglong = 2863311530;
    if (popcount64(x4 as c_ulonglong) != 16) {
        return 1;
    }
    var x5: c_short = -1;
    if (popcount64((x5 as c_ushort) as c_ulonglong) != 16) {
        return 1;
    }
    var x6: c_schar = -120;
    if (popcount64((x6 as c_uchar) as c_ulonglong) != 2) {
        return 1;
    }
    return 0;
}
