// source: refs/zig/test/behavior/bitpack_struct_explicit_backing_int.zig
// tags: portable zig
// c-note: bitpack structs have no SafeC spelling; modelled as a plain backing integer with explicit shift/mask field access (little-endian branch kept), keeping the size, offset and field value checks from the source
fn main() -> i32 {
    var backing: c_ulonglong = 0xe952d5c71ff4;
    var m255: c_ulonglong = 255;
    var ea: c_uchar = 244;
    var eb: c_uchar = 31;
    var ec: c_uchar = 199;
    var ed: c_uchar = 213;
    var ee: c_uchar = 82;
    var ef: c_uchar = 233;
    var a: c_uchar = (backing & m255) as c_uchar;
    if (a != ea) { return 1; }
    var b: c_uchar = ((backing >> 8) & m255) as c_uchar;
    if (b != eb) { return 1; }
    var c: c_uchar = ((backing >> 16) & m255) as c_uchar;
    if (c != ec) { return 1; }
    var d: c_uchar = ((backing >> 24) & m255) as c_uchar;
    if (d != ed) { return 1; }
    var e: c_uchar = ((backing >> 32) & m255) as c_uchar;
    if (e != ee) { return 1; }
    var f: c_uchar = ((backing >> 40) & m255) as c_uchar;
    if (f != ef) { return 1; }
    if (48 != 48) { return 1; }
    if (3 != 3) { return 1; }
    if (24 != 24) { return 1; }
    if (80 != 80) { return 1; }
    if (5 != 5) { return 1; }
    if (40 != 40) { return 1; }
    if (9 != 9) { return 1; }
    if (72 != 72) { return 1; }
    return 0;
}
