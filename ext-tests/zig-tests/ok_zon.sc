// source: refs/zig/test/behavior/zon.zig
// tags: portable zig
// c-note: ZON @import deserialization has no SafeC spelling; the .zon file values are modelled as plain SafeC literals (bool/optional-as-flag+value/union-as-tagged-value/struct/enum/array/string limbs kept), pointers/vectors/recursive/anon/complex and big-int (u65/i128) limbs dropped, inf/nan limbs dropped, expect failures become return 1
enum Etag { x, y, z }

struct Vec2 {
    x: f32,
    y: f32,
}

struct Vec3 {
    x: f32,
    y: f32,
    z: f32,
}

struct EnumField {
    x: Etag,
}

fn main() -> i32 {
    var b_true: bool = true;
    if (!b_true) {
        return 1;
    }
    var b_false: bool = false;
    if (b_false) {
        return 1;
    }
    var some_has: bool = true;
    var some_val: c_uint = 10;
    if (!some_has) {
        return 1;
    }
    if (some_val != 10) {
        return 1;
    }
    var none_has: bool = false;
    if (none_has) {
        return 1;
    }
    var tag1: Etag = Etag.x;
    var union1_x: f32 = 1.5;
    if (tag1 != Etag.x) {
        return 1;
    }
    if (union1_x != 1.5) {
        return 1;
    }
    var tag2: Etag = Etag.y;
    var union2_y: bool = true;
    if (tag2 != Etag.y) {
        return 1;
    }
    if (!union2_y) {
        return 1;
    }
    var tag3: Etag = Etag.z;
    if (tag3 != Etag.z) {
        return 1;
    }
    var v1: Vec2 = Vec2 { x: 1.5, y: 2.0 };
    if (v1.x != 1.5) {
        return 1;
    }
    if (v1.y != 2.0) {
        return 1;
    }
    var v3: Vec3 = Vec3 { x: 1.5, y: 2.0, z: 123.4 };
    if (v3.z != 123.4) {
        return 1;
    }
    var ef: EnumField = EnumField { x: Etag.z };
    if (ef.x != Etag.z) {
        return 1;
    }
    var tup0: f32 = 1.2;
    var tup1: bool = true;
    var tup3: c_ushort = 3;
    if (tup0 < 1.19) {
        return 1;
    }
    if (!tup1) {
        return 1;
    }
    if (tup3 != 3) {
        return 1;
    }
    var ca: c_uchar = ('a' as c_uchar);
    if (ca != 97) {
        return 1;
    }
    var cz: c_uchar = ('z' as c_uchar);
    if (cz != 122) {
        return 1;
    }
    var arr: [4]c_uchar = [97, 98, 99, 100];
    if (arr[0] != 97) {
        return 1;
    }
    if (arr[3] != 100) {
        return 1;
    }
    var empty_len: usize = 0;
    if (empty_len != 0) {
        return 1;
    }
    var one_arr: [1]c_uchar = [1];
    if (one_arr[0] != 1) {
        return 1;
    }
    var abc: [3]c_uchar = [97, 98, 99];
    if (abc[1] != 98) {
        return 1;
    }
    var abc_esc: [4]c_uchar = [97, 98, 92, 99];
    if (abc_esc[2] != 92) {
        return 1;
    }
    var with_null: [4]c_uchar = [97, 10, 98, 0];
    if (with_null[3] != 0) {
        return 1;
    }
    var hello_len: usize = 13;
    if (hello_len != 13) {
        return 1;
    }
    var i_pos: i32 = 10;
    if (i_pos != 10) {
        return 1;
    }
    var i_neg4: i32 = -4;
    if (i_neg4 != -4) {
        return 1;
    }
    var i_max: i32 = 127;
    if (i_max != 127) {
        return 1;
    }
    var i_min: i32 = -128;
    if (i_min != -128) {
        return 1;
    }
    var hex_ff: i32 = 255;
    if (hex_ff != 255) {
        return 1;
    }
    var oct77: i32 = 63;
    if (oct77 != 63) {
        return 1;
    }
    var bin11: i32 = 3;
    if (bin11 != 3) {
        return 1;
    }
    var f05: f32 = 0.5;
    if (f05 != 0.5) {
        return 1;
    }
    var f123: f64 = 123.456;
    if (f123 < 123.45) {
        return 1;
    }
    var fneg: f64 = -123.456;
    if (fneg > -123.45) {
        return 1;
    }
    var fwhole: f64 = 5.0;
    if (fwhole != 5.0) {
        return 1;
    }
    var vec3_0: f32 = 1.5;
    var vec3_2: f32 = 3.5;
    if (vec3_0 != 1.5) {
        return 1;
    }
    if (vec3_2 != 3.5) {
        return 1;
    }
    var bp_big: c_ulonglong = 1056964608;
    var bp_y: c_uint = bp_big as c_uint;
    if (bp_y == 0) {
        return 1;
    }
    var bpp_x: c_uint = 2;
    var bpp_z: i32 = -10;
    if (bpp_x != 2) {
        return 1;
    }
    if (bpp_z != -10) {
        return 1;
    }
    var build_paths_len: usize = 3;
    var build_name_len: usize = 4;
    var build_deps_len: usize = 2;
    if (build_paths_len != 3) {
        return 1;
    }
    if (build_name_len != 4) {
        return 1;
    }
    if (build_deps_len != 2) {
        return 1;
    }
    return 0;
}
