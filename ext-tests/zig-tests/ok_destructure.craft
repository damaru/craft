// source: refs/zig/test/behavior/destructure.zig
// tags: portable zig
// c-note: tuple/array destructuring modelled as separate assignments from array elements; comptime type assertions dropped, runtime arithmetic kept, expect() failures become return 1
fn main() -> i32 {
    var tup: [3]c_uint = [1, 2, 3];
    var x: c_uint = tup[0];
    var y: c_ushort = tup[1] as c_ushort;
    var z: c_ulonglong = tup[2] as c_ulonglong;
    if (x != 1) {
        return 1;
    }
    if (y != 2) {
        return 1;
    }
    if (z != 3) {
        return 1;
    }
    var w: c_uchar = 1;
    var xx: c_uchar = 2;
    var yy: c_uchar = 3;
    var zz: c_uchar = 4;
    w = 5;
    xx = 6;
    yy = 7;
    zz = 8;
    w += 1;
    xx -= 2;
    yy *= 3;
    zz /= 4;
    if (w != 6) {
        return 1;
    }
    if (xx != 4) {
        return 1;
    }
    if (yy != 21) {
        return 1;
    }
    if (zz != 2) {
        return 1;
    }
    var arr: [3]c_uint = [10, 20, 30];
    var ax: c_uint = arr[0];
    var ay: c_uint = arr[1];
    var az: c_uint = arr[2];
    if (ax != 10) {
        return 1;
    }
    if (ay != 20) {
        return 1;
    }
    if (az != 30) {
        return 1;
    }
    var runtime: c_uint = 42;
    var b: c_uint = runtime;
    var d: c_uint = runtime;
    if (b != 42) {
        return 1;
    }
    if (d != 42) {
        return 1;
    }
    return 0;
}
