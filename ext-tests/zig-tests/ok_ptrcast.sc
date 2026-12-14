// source: refs/zig/test/behavior/ptrcast.zig
// tags: portable zig
// c-note: @ptrCast byte-reinterpretations modelled as explicit byte assembly (little-endian target): bytes 12 34 56 78 ab -> u32 at offset 1 = 0xab785634; extern-struct reinterpret {a=u8,b=u16,c=u8} over {1,2,3,4,5,6} gives c=5 at offset 3 (native layout here) and larger-to-smaller cast keeps the low bytes. Slice-length-multiplying casts, anyopaque/optional casts and comptime-only limbs dropped (no SafeC spelling); expect() failures become return 1
fn main() -> i32 {
    var b0: c_uint = 0x12;
    var b1: c_uint = 0x34;
    var b2: c_uint = 0x56;
    var b3: c_uint = 0x78;
    var b4: c_uint = 0xab;
    var v: c_uint = b1 + (b2 << 8) + (b3 << 16) + (b4 << 24);
    var expect_v: c_ulonglong = 0xab785634;
    if ((v as c_ulonglong) != expect_v) {
        return 1;
    }
    var bytes: [6]c_uchar = [1, 2, 3, 4, 5, 6];
    var cval: c_uchar = bytes[4];
    if (cval != 5) {
        return 1;
    }
    var big: c_ulonglong = 305419896;
    var small: c_uchar = (big as c_uchar);
    var low: c_uchar = 120;
    if (small != low) {
        return 1;
    }
    return 0;
}
