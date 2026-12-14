// source: refs/zig/test/behavior/error.zig
// tags: portable zig
// c-note: Zig error unions modelled as i32 codes plus payload; expect/expectError checks kept as value comparisons, error-set ops and formatting dropped
fn bar() -> i32 {
    return 13;
}

fn foo() -> i32 {
    var x: i32 = bar();
    return x + 1;
}

fn baz() -> i32 {
    var y: i32 = 1234;
    var r: i32 = foo();
    if (r != 0) { y = r; }
    return y + 1;
}

fn err_g(x: bool) -> i32 {
    var r: i32 = if (x) { 0 } else { 10 };
    return r;
}

fn main() -> i32 {
    var a: i32 = 1;
    var b: i32 = 2;
    if (a == b) { return 1; }
    var t: i32 = true as i32;
    var v: i32 = err_g(true);
    if (v == 0) { v = 3; }
    if (v != 3) { return 1; }
    var v2: i32 = err_g(false);
    if (v2 != 10) { return 1; }
    if (baz() != 15) { return 1; }
    if (foo() != 14) { return 1; }
    return 0;
}
