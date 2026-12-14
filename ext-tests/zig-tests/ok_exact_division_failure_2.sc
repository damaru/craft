// source: refs/zig/test/errors/exact_division_failure
// tags: portable zig
// c-note: comptime @divExact(10,3) remainder kept as remainder check on constants
fn entry() -> void {
    var a: i32 = 10;
    var b: i32 = 3;
    if ((a % b) != 0) {
        a = 1;
    }
}
