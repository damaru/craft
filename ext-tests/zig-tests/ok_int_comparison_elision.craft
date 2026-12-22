// source: refs/zig/test/behavior/int_comparison_elision.zig
// tags: portable zig
// c-note: comptime elided comparisons on u0/u1/i1/u4 etc modelled at runtime with i32 values in range; guaranteed-result branches kept as checks; -1 == -3>>2 kept
fn main() -> i32 {
    var v: i32 = 0;
    if (0 > v) { return 1; }
    if (-1 < v) { } else { return 1; }
    if (7 >= v) { } else { return 1; }
    if (v < 8) { } else { return 1; }
    if (v > 7) { return 1; }
    var s: i32 = -3;
    if ((-1) == (s >> 2)) { } else { return 1; }
    return 0;
}
