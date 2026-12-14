// source: refs/zig/test/behavior/array.zig
// tags: portable zig
// c-note: core array behaviour kept as fixed arrays; slices/concat/sentinels/vectors/comptime-only limbs dropped (no SafeC spelling), expect() failures become return 1
fn main() -> i32 {
    var array: [5]c_uint = [0, 0, 0, 0, 0];
    var i: c_uint = 0;
    var five: c_uint = 5;
    var one: c_uint = 1;
    while (i < five) {
        array[i as usize] = i + one;
        i = array[i as usize];
    }
    i = 0;
    var acc: c_uint = 0;
    while (i < five) {
        acc += array[i as usize];
        i += one;
    }
    var e15: c_uint = 15;
    if (acc != e15) {
        return 1;
    }
    var hex: [4]c_ushort = [4096, 256, 16, 1];
    var e256: c_ushort = 256;
    if (hex[1] != e256) {
        return 1;
    }
    var nested: [2][2]c_uchar = [[1, 2], [3, 4]];
    var e1: c_uchar = 1;
    var e4: c_uchar = 4;
    if (nested[0][0] != e1) {
        return 1;
    }
    if (nested[1][1] != e4) {
        return 1;
    }
    var copy0: [2]c_uchar = nested[0];
    nested[0][1] = 15;
    var e2u: c_uchar = 2;
    if (copy0[1] != e2u) {
        return 1;
    }
    var two: i32 = 2;
    var single: [1]i32 = [two];
    if (single[0] != 2) {
        return 1;
    }
    var plusarr: [11]bool = [false, false, false, false, false, false, false, false, false, false, false];
    var side: c_uint = 0;
    side += one;
    side += 2;
    side += 4;
    side += 8;
    if (side != e15) {
        return 1;
    }
    if (plusarr[0]) {
        return 1;
    }
    return 0;
}
