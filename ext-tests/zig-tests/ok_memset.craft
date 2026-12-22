// source: refs/zig/test/behavior/memset.zig
// tags: portable zig needs-libc
// c-note: @memset on array pointers/slices modelled with explicit loops; sentinel-preserving case reduced to plain array fill, expect failures become return 1
fn main() -> i32 {
    var foo: [20]c_uchar = [0, ..];
    var i: usize = 0;
    while (i < 20) {
        foo[i] = 'A' as c_uchar;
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
    var wide: [20]c_uint = [0, ..];
    i = 0;
    while (i < 20) {
        wide[i] = 1234;
        i += 1;
    }
    if (wide[0] != 1234) {
        return 1;
    }
    if (wide[11] != 1234) {
        return 1;
    }
    if (wide[19] != 1234) {
        return 1;
    }
    return 0;
}
