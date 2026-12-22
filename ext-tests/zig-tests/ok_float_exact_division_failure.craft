// source: refs/zig/test/errors/float_exact_division_failure
// tags: portable zig
// c-note: comptime @divExact(10.0,3.0) remainder kept as remainder check via truncated integer division
fn entry() -> void {
    var a: i32 = 10;
    var b: i32 = 3;
    if ((a % b) != 0) {
        a = 1;
    }
}
