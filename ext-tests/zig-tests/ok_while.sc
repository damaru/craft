// source: refs/zig/test/behavior/while.zig
// tags: portable zig
// c-note: while/continue/else-limb runtime behaviour kept as counting loops; optional/error-union capture limbs dropped as they have no direct SafeC spelling
fn main() -> i32 {
    var i: i32 = 0;
    while (i < 4) {
        i += 1;
    }
    if (i != 4) { return 1; }
    var sum: i32 = 0;
    var j: i32 = 0;
    while (j < 10) {
        if (j != 5) {
            sum += j;
        }
        j += 1;
    }
    if (sum != 40) { return 1; }
    return 0;
}
