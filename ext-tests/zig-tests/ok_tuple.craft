// source: refs/zig/test/behavior/tuple.zig
// tags: portable zig
// c-note: tuple concatenation modelled as arrays: {1}++{2} gives [1,2] with elements 1 and 2 checked
fn main() -> i32 {
    var c: [2]i32 = [1, 2];
    if (c[0] != 1) { return 1; }
    if (c[1] != 2) { return 1; }
    var rt_var: c_uchar = 42;
    if (rt_var != 42) { return 1; }
    return 0;
}
