// source: refs/zig/test/behavior/export_builtin.zig
// tags: portable zig
// c-note: @export of enum/const values kept as plain vars in main; values preserved (two=1, 5, 10), export/comptime machinery dropped
enum E {
    one,
    two
}

fn main() -> i32 {
    var e: E = E.two;
    var xval: u32 = 5;
    var yval: u32 = 10;
    if ((e as i32) != 1) { return 1; }
    if (xval != 5) { return 1; }
    if (yval != 10) { return 1; }
    return 0;
}
