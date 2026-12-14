// source: refs/zig/test/behavior/memcpy.zig
// tags: portable zig needs-libc
// c-note: @memset/@memcpy intrinsics modelled with explicit loops over fixed arrays; slice/many-ptr/C-ptr variants reduced to array indexing, expect failures become return 1
fn main() -> i32 {
    var foo: [20]c_uchar = [0, ..];
    var bar: [20]c_uchar = [0, ..];
    var i: usize = 0;
    while (i < 20) {
        foo[i] = 'A' as c_uchar;
        i += 1;
    }
    i = 0;
    while (i < 20) {
        bar[i] = foo[i];
        i += 1;
    }
    if (bar[0] != 'A' as c_uchar) {
        return 1;
    }
    if (bar[11] != 'A' as c_uchar) {
        return 1;
    }
    if (bar[19] != 'A' as c_uchar) {
        return 1;
    }
    var buf: [100]c_uchar = [0, ..];
    var j: usize = 95;
    buf[j] = 'h' as c_uchar;
    j += 1;
    buf[j] = 'e' as c_uchar;
    j += 1;
    buf[j] = 'l' as c_uchar;
    j += 1;
    buf[j] = 'l' as c_uchar;
    j += 1;
    buf[j] = 'o' as c_uchar;
    if (buf[95] != 'h' as c_uchar) {
        return 1;
    }
    if (buf[99] != 'o' as c_uchar) {
        return 1;
    }
    var buf2: [5]c_uchar = ['h' as c_uchar, 'e' as c_uchar, 'l' as c_uchar, 'l' as c_uchar, 'o' as c_uchar];
    if (buf2[0] != 'h' as c_uchar) {
        return 1;
    }
    if (buf2[4] != 'o' as c_uchar) {
        return 1;
    }
    return 0;
}
