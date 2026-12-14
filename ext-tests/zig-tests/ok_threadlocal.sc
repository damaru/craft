// source: refs/zig/test/behavior/threadlocal.zig
// tags: portable zig
// c-note: threadlocal qualifier has no SafeC spelling; modelled as plain var incremented 1234 -> 1235
var t: i32 = 1234;
fn main() -> i32 {
    t = t + 1;
    if (t != 1235) { return 1; }
    return 0;
}
