// source: refs/zig/test/behavior/fn.zig
// tags: portable zig
// c-note: function local/mutable/block-scope checks kept as plain fns and scoped blocks; weird-name, inline-fn alias and comptime-capture inner-fn cases dropped
fn testParamsAdd(a: i32, b: i32) -> i32 {
    return a + b;
}

fn testLocVars(b: i32) -> i32 {
    var a: i32 = 1;
    if ((a + b) != 3) { return 1; }
    return 0;
}

fn main() -> i32 {
    if (testParamsAdd(22, 11) != 33) { return 1; }
    if (testLocVars(2) != 0) { return 1; }
    var zero: i32 = 0;
    if (zero != 0) { return 1; }
    var i: i32 = 0;
    while (i != 3) {
        i += 1;
    }
    if (i != 3) { return 1; }
    var c: i32 = 0;
    {
        var no_conflict: i32 = 5;
        if (no_conflict != 5) { return 1; }
        c = no_conflict;
    }
    {
        var no_conflict2: i32 = 10;
        c = no_conflict2;
    }
    if (c != 10) { return 1; }
    return 0;
}
