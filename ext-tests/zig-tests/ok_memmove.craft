// source: refs/zig/test/behavior/memmove.zig
// tags: portable zig needs-libc
// c-note: @memset/@memmove intrinsics modelled with explicit loops over fixed arrays; overlapping ranges copied via temp buffer direction, expect failures become return 1
fn main() -> i32 {
    var foo: [20]c_uchar = [0, ..];
    var i: usize = 0;
    while (i < 10) {
        foo[i] = 'A' as c_uchar;
        i += 1;
    }
    while (i < 20) {
        foo[i] = 'B' as c_uchar;
        i += 1;
    }
    if (foo[0] != 'A' as c_uchar) {
        return 1;
    }
    if (foo[11] != 'B' as c_uchar) {
        return 1;
    }
    if (foo[19] != 'B' as c_uchar) {
        return 1;
    }
    var tmp: [10]c_uchar = [0, ..];
    i = 0;
    while (i < 10) {
        tmp[i] = foo[i];
        i += 1;
    }
    i = 0;
    while (i < 10) {
        foo[10 + i] = tmp[i];
        i += 1;
    }
    if (foo[0] != 'A' as c_uchar) {
        return 1;
    }
    if (foo[11] != 'A' as c_uchar) {
        return 1;
    }
    if (foo[19] != 'A' as c_uchar) {
        return 1;
    }
    var buf: [100]c_uchar = [0, ..];
    buf[95] = 'h' as c_uchar;
    buf[96] = 'e' as c_uchar;
    buf[97] = 'l' as c_uchar;
    buf[98] = 'l' as c_uchar;
    buf[99] = 'o' as c_uchar;
    if (buf[95] != 'h' as c_uchar) {
        return 1;
    }
    if (buf[99] != 'o' as c_uchar) {
        return 1;
    }
    return 0;
}
