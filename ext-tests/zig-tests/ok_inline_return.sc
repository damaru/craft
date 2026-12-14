// source: refs/zig/test/errors/inline_return
// tags: portable zig
// c-note: inline select on runtime cond returning comptime_int literals 2/1 modelled as plain runtime branches; cond true picks 2
fn select(cond: bool, a: i32, b: i32) -> i32 {
    if (cond) { return a; }
    return b;
}
fn main() -> i32 {
    var x: c_uint = 5;
    if (select(x > 0, 2, 1) != 2) { return 1; }
    if (select(x > 100, 2, 1) != 1) { return 1; }
    return 0;
}
