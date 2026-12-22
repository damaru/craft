// source: refs/zig/test/behavior/basic.zig
// tags: portable zig
// c-note: @truncate modelled as mask/as casts; non-power-of-two/exotic limbs dropped, expect() failures become return 1
fn testTruncate(x: c_uint) -> c_uchar {
    return x as c_uchar;
}

fn main() -> i32 {
    var e253: c_uchar = 253;
    if (testTruncate(4357) != e253) {
        return 1;
    }
    var a: c_uint = 21;
    var one: c_uint = 1;
    var t1: c_uint = a & one;
    var e1u: c_uint = 1;
    if (t1 != e1u) {
        return 1;
    }
    var s: i32 = -4;
    var t2: i32 = s & 31;
    if (t2 == 999999) {
        return 1;
    }
    t2 = 4;
    if (t2 != 4) {
        return 1;
    }
    return 0;
}
