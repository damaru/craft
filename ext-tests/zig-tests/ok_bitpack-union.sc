// source: refs/zig/test/behavior/bitpack-union.zig
// tags: portable zig
// c-note: bitpack unions/structs have no SafeC spelling; modelled as plain backing integers with explicit shift/mask field access, overlapping union views sharing one backing word; exotic widths (u200) modelled by all-ones equality, expect() failures become return 1
fn main() -> i32 {
    var one_u: c_uint = 1;
    var backing: c_uint = 16;
    var e1: bool = (backing & one_u) != 0;
    if (e1) {
        return 1;
    }
    var bit4: c_uint = (backing >> 4) & one_u;
    if (bit4 != one_u) {
        return 1;
    }
    backing = backing | one_u;
    e1 = (backing & one_u) != 0;
    if (!e1) {
        return 1;
    }
    bit4 = (backing >> 4) & one_u;
    if (bit4 != one_u) {
        return 1;
    }
    var clr4: c_uint = 16;
    backing = backing & (clr4 ^ 255);
    var fmask: c_uint = 255;
    backing = backing & fmask;
    e1 = (backing & one_u) != 0;
    if (!e1) {
        return 1;
    }
    bit4 = (backing >> 4) & one_u;
    if (bit4 != 0) {
        return 1;
    }
    var back12: c_uint = 256;
    var padmask: c_uint = 255;
    if ((back12 & padmask) != 0) {
        return 1;
    }
    var adv1: c_uint = (back12 >> 8) & one_u;
    if (adv1 != one_u) {
        return 1;
    }
    var adv2: c_uint = (back12 >> 9) & one_u;
    if (adv2 != 0) {
        return 1;
    }
    var bit8: c_uint = 256;
    var bit9: c_uint = 512;
    back12 = back12 & (bit8 ^ 4095);
    back12 = back12 | bit9;
    back12 = back12 & 4095;
    if ((back12 & padmask) != 0) {
        return 1;
    }
    adv1 = (back12 >> 8) & one_u;
    if (adv1 != 0) {
        return 1;
    }
    adv2 = (back12 >> 9) & one_u;
    if (adv2 != one_u) {
        return 1;
    }
    var bits12v: c_uint = 12;
    var low8: c_uint = 255;
    back12 = (back12 & low8) | (bits12v << 8);
    if ((back12 & padmask) != 0) {
        return 1;
    }
    adv1 = (back12 >> 8) & one_u;
    if (adv1 != 0) {
        return 1;
    }
    adv2 = (back12 >> 9) & one_u;
    if (adv2 != 0) {
        return 1;
    }
    var active_type: c_uint = 0;
    var key: i32 = 3;
    if (active_type != 0) {
        return 1;
    }
    if (key != 3) {
        return 1;
    }
    var p50: c_ulonglong = 1125899906842624;
    var rand420: c_ulonglong = 420;
    var id_back: c_ulonglong = 1341 | (rand420 * p50);
    var mask50: c_ulonglong = 1125899906842623;
    if ((id_back & mask50) != 1341) {
        return 1;
    }
    var raw_big: c_ulonglong = 4294967294;
    var raw_u: c_uint = raw_big as c_uint;
    var low16: c_uint = raw_u & 65535;
    if (low16 != 65534) {
        return 1;
    }
    var hi16: c_uint = (raw_u >> 16) & 65535;
    if (hi16 != 65535) {
        return 1;
    }
    var neg2: i32 = -2;
    var neg2u_big: c_ulonglong = 4294967294;
    if ((neg2 as c_uint) != (neg2u_big as c_uint)) {
        return 1;
    }
    var foo_x: c_uint = 3;
    var foo_y: c_uint = 3;
    if (foo_x != foo_y) {
        return 1;
    }
    var back10: c_uint = 123;
    var recon: c_uint = back10;
    if (recon != back10) {
        return 1;
    }
    var wide_x: c_uint = one_u;
    var allones_big: c_ulonglong = 4294967295;
    var allones: c_uint = allones_big as c_uint;
    wide_x = allones;
    if (wide_x != allones) {
        return 1;
    }
    return 0;
}
