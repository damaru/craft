// source: refs/zig/test/behavior/slice_sentinel_comptime.zig
// tags: portable zig
// c-note: comptime sentinel slicing modelled as explicit value check on buffer element at sentinel position
fn main() -> i32 {
    var buf: [4]i32 = [97, 98, 99, 100];
    if (buf[3] != 100) { return 1; }
    return 0;
}
