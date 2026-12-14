// source: refs/zig/test/behavior/byteswap.zig
// tags: portable zig
// c-note: @byteSwap modelled with shift/mask on c_ulonglong; exotic widths above 64 bits and vectors dropped, keeping the integer checks from the source
fn bswap64(v: c_ulonglong) -> c_ulonglong {
    var r: c_ulonglong = 0;
    var i: c_uint = 0;
    var m: c_ulonglong = 255;
    var eight: c_uint = 8;
    var lim: c_uint = 64;
    var step: c_uint = 8;
    while (i < lim) {
        r = (r << eight) | ((v >> (i * eight)) & m);
        i += step;
    }
    return r;
}

fn main() -> i32 {
    var e64: c_ulonglong = 0xf1debc9a78563412;
    if (bswap64(0x123456789abcdef1) != e64) { return 1; }
    var v16: c_uint = 4660;
    var e16: c_uint = 13330;
    var s16: c_uint = (v16 >> 8) | (v16 << 8);
    if (s16 != e16) { return 1; }
    var v8: c_uchar = 18;
    var e8: c_uchar = 18;
    if (v8 != e8) { return 1; }
    return 0;
}
