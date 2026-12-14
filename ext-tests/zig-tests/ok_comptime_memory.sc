// source: refs/zig/test/behavior/comptime_memory.zig
// tags: portable zig
// c-note: comptime type-punning of memory modelled as explicit as-casts between same-width ints; bitpack/linker-value limbs dropped (no SafeC spelling), expect() failures become return 1
fn main() -> i32 {
    var x: c_uint = 0;
    var v: i32 = -1;
    x = v as c_uint;
    var maxu_big: c_ulonglong = 4294967295;
    var maxu: c_uint = maxu_big as c_uint;
    if (x != maxu) {
        return 1;
    }
    var arr: [11]c_uint = [0, ..];
    var last: i32 = -1;
    arr[10] = last as c_uint;
    if (arr[10] != maxu) {
        return 1;
    }
    var inst_x: c_uint = 0;
    var vv: i32 = -2;
    inst_x = vv as c_uint;
    var exp2_big: c_ulonglong = 4294967294;
    var exp2: c_uint = exp2_big as c_uint;
    if (inst_x != exp2) {
        return 1;
    }
    var a: c_uint = 0;
    var p: ptr c_uint = (&a) as ptr c_uint;
    *p = 1;
    *p = 2;
    *p = 1;
    if (a != 1) {
        return 1;
    }
    var acc: c_uint = 0;
    acc += 1;
    acc += 1;
    if (acc != 2) {
        return 1;
    }
    var bytes: [5]c_uchar = [104, 101, 108, 108, 111];
    if (bytes[0] != 104) {
        return 1;
    }
    var s0: c_uchar = 123;
    if (s0 != 123) {
        return 1;
    }
    s0 = 72;
    if (s0 != 72) {
        return 1;
    }
    return 0;
}
