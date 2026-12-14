// source: refs/zig/test/behavior/eval.zig
// tags: portable zig
// c-note: comptime eval checks kept as runtime equivalents: recursive fibonacci, if-expressions, inline loop sum, static add; builtin/arch skips dropped
fn fibonacci(x: i32) -> i32 {
    if (x <= 1) { return 1; }
    return fibonacci(x - 1) + fibonacci(x - 2);
}

fn unwrapAddOne(v: i32) -> i32 {
    return v + 1;
}

fn staticAdd(a: i32, b: i32) -> i32 {
    return a + b;
}

fn gimme1or2(a: bool) -> i32 {
    var x: i32 = 1;
    var y: i32 = 2;
    var z: i32 = if (a) { x } else { y };
    return z;
}

fn singleExpr(x: i32, b: bool) -> i32 {
    var literal: i32 = 3;
    var result: i32 = if (b) { literal } else { x };
    return result;
}

fn main() -> i32 {
    if (fibonacci(7) != 13) { return 1; }
    if (unwrapAddOne(1234) != 1235) { return 1; }
    if (staticAdd(1, 2) != 3) { return 1; }
    if (gimme1or2(true) != 1) { return 1; }
    if (gimme1or2(false) != 2) { return 1; }
    if (singleExpr(1, true) != 3) { return 1; }
    var i: i32 = 0;
    var sum: i32 = 0;
    while (i <= 5) {
        sum += i;
        i += 1;
    }
    if (sum != 15) { return 1; }
    return 0;
}
