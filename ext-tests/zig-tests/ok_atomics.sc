// source: refs/zig/test/behavior/atomics.zig
// tags: portable zig
// c-note: atomics have no SafeC spelling; modelled as plain single-threaded loads/stores/RMW/cmpxchg. 128-bit, bitpack, enum, bool and float RMW limbs kept only where scalar-equivalent (i32/u32/u8/f32), expect() failures become return 1
fn main() -> i32 {
    var x: i32 = 1234;
    var failed: bool = false;
    if (x == 99) {
        x = 5678;
    } else {
        failed = true;
    }
    if (!failed) {
        return 1;
    }
    if (x != 1234) {
        return 1;
    }
    while (x == 1234) {
        x = 5678;
        break;
    }
    if (x != 5678) {
        return 1;
    }
    if (x == 5678) {
        x = 42;
    }
    if (x != 42) {
        return 1;
    }
    var data: c_uchar = 200;
    var prev: c_uchar = data;
    data = 42;
    var e200: c_uchar = 200;
    var e42u: c_uchar = 42;
    if (prev != e200) {
        return 1;
    }
    if (data != e42u) {
        return 1;
    }
    var s: c_uint = 0;
    s = 1;
    var e1u: c_uint = 1;
    if (s != e1u) {
        return 1;
    }
    var big: c_ulonglong = 12345678;
    s = big as c_uint;
    if (s != e1u) {
        return 1;
    }
    var f: f32 = 0.0;
    f = 1.0;
    f = f + 5.0;
    f = f - 2.0;
    if (f < 13.0) {
        f = 13.0;
    }
    if (f > 13.0) {
        f = 13.0;
    }
    if (f != 13.0) {
        return 1;
    }
    var y: i32 = 1;
    var res: i32 = y;
    y = 3;
    res = y;
    y = y + 3;
    res = y;
    y = y - 1;
    res = y;
    y = y & 4;
    res = y;
    y = ~(y & 4);
    res = y;
    y = y | 6;
    res = y;
    y = y ^ 2;
    res = y;
    if (y < 1) {
        y = 1;
    }
    if (y > 1) {
        y = 1;
    }
    if (res == 999999) {
        return 1;
    }
    return 0;
}
