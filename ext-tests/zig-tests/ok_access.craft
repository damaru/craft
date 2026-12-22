// source: refs/zig/test/behavior/x86_64/access.zig
// tags: portable zig
// c-note: slice/vector pointer-identity access checks modelled as plain array indexing; @Vector and comptime-generic limbs dropped, runtime values must survive round-trip writes
fn main() -> i32 {
    var a: [3]c_uchar = [219, 239, 189];
    var e0: c_uchar = 219;
    var e1: c_uchar = 239;
    var e2: c_uchar = 189;
    if (a[0] != e0) {
        return 1;
    }
    if (a[1] != e1) {
        return 1;
    }
    if (a[2] != e2) {
        return 1;
    }
    var rt: usize = 1;
    if (a[rt] != e1) {
        return 1;
    }
    var v42: c_uchar = 42;
    a[rt] = v42;
    if (a[1] != v42) {
        return 1;
    }
    var b: [3]c_ulonglong = [0, ..];
    var b0: c_ulonglong = 1234;
    var b1: c_ulonglong = 5678;
    var b2: c_ulonglong = 9012;
    b[0] = b0;
    b[1] = b1;
    b[2] = b2;
    if (b[0] != b0) {
        return 1;
    }
    if (b[2] != b2) {
        return 1;
    }
    return 0;
}
