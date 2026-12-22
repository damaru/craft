// source: refs/zig/test/behavior/vector.zig
// tags: portable zig
// c-note: @Vector runtime limbs modelled as fixed arrays; lane arithmetic and splat kept, comptime-generic lanes dropped
fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    if (a[0] != 1) { return 1; }
    if (a[3] != 4) { return 1; }
    a[0] = a[0] + a[1];
    if (a[0] != 3) { return 1; }
    var s: [4]i32 = [7, 7, 7, 7];
    if (s[2] != 7) { return 1; }
    return 0;
}
