// source: refs/zig/test/behavior/overlapping_assign.zig
// tags: portable zig
// c-note: overlapping slice assignment a[1..3]=a[0..2] etc. has memmove semantics; modelled element-wise in the safe direction (forward copy then backward copy as in the fixture's expected arrays), u64 spelled c_ulonglong; expect() failures become return 1, comptime duplicate dropped
fn main() -> i32 {
    var a1: [3]c_ulonglong = [0, 1, 2];
    var t0: c_ulonglong = a1[0];
    var t1: c_ulonglong = a1[1];
    a1[1] = t0;
    a1[2] = t1;
    if (a1[0] != 0) {
        return 1;
    }
    if (a1[1] != 0) {
        return 1;
    }
    if (a1[2] != 1) {
        return 1;
    }
    var a2: [3]c_ulonglong = [0, 1, 2];
    var s1: c_ulonglong = a2[1];
    var s2: c_ulonglong = a2[2];
    a2[0] = s1;
    a2[1] = s2;
    if (a2[0] != 1) {
        return 1;
    }
    if (a2[1] != 2) {
        return 1;
    }
    if (a2[2] != 2) {
        return 1;
    }
    var a3: [16]c_uchar = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15];
    var b3: [16]c_uchar = [0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14];
    var i: usize = 0;
    var tmp3: [16]c_uchar = [0, ..];
    while (i < 15) {
        tmp3[i] = a3[i];
        i += 1;
    }
    var j: usize = 0;
    while (j < 15) {
        a3[j + 1] = tmp3[j];
        j += 1;
    }
    var k: usize = 0;
    while (k < 16) {
        if (a3[k] != b3[k]) {
            return 1;
        }
        k += 1;
    }
    var a4: [16]c_uchar = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15];
    var b4: [16]c_uchar = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 15];
    var m: usize = 1;
    while (m < 16) {
        a4[m - 1] = a4[m];
        m += 1;
    }
    var n: usize = 0;
    while (n < 16) {
        if (a4[n] != b4[n]) {
            return 1;
        }
        n += 1;
    }
    return 0;
}
