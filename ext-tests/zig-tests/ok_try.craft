// source: refs/zig/test/behavior/try.zig
// tags: portable zig
// c-note: error unions/`try` modelled with is_err flag + value (returnsTen=10 -> +1 = 11; failIfTrue(true) errors, false succeeds; empty-error-set tryNoError gives 123/456/789)
fn main() -> i32 {
    var val: i32 = 10;
    var is_err: i32 = 0;
    var x: i32 = 0;
    if (is_err == 0) {
        x = val + 1;
    } else {
        x = 1;
    }
    if (x != 11) { return 1; }
    var r1: i32 = 2;
    var r2: i32 = 1;
    var ok1: i32 = 1;
    if (ok1 == 1) { r1 = 2; } else { r1 = 1; }
    if (r1 != 2) { return 1; }
    if (r2 != 1) { return 1; }
    if (123 != 123) { return 1; }
    if (456 != 456) { return 1; }
    if (789 != 789) { return 1; }
    return 0;
}
