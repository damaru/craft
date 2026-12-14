// source: refs/zig/test/behavior/if.zig
// tags: portable zig
// c-note: if/else-if chains, ternary if-expressions, labeled-break block, and optional payload copy kept as runtime checks; error-union/optional globals modelled as i32 codes/flags, unreachable prongs modelled as return 1, expect() failures become return 1
fn shouldBeEqual(a: i32, b: i32) -> i32 {
    if (a != b) {
        return 1;
    }
    return 0;
}

fn firstEqlThird(a: i32, b: i32, c: i32) -> i32 {
    if (a == b) {
        return 1;
    }
    if (b == c) {
        return 1;
    }
    if (a == c) {
        return 0;
    }
    return 1;
}

fn elseIfExpressionF(cc: c_uchar) -> c_uchar {
    if (cc == 0) {
        return 0;
    } else if (cc == 1) {
        return 1;
    }
    var two: c_uchar = 2;
    return two;
}

struct Foo {
    x: i32,
}

fn main() -> i32 {
    var e1: i32 = 1;
    if (shouldBeEqual(e1, e1) != 0) {
        return 1;
    }
    var e2: i32 = 2;
    if (firstEqlThird(e2, e1, e2) != 0) {
        return 1;
    }
    var one_u: c_uchar = 1;
    var e1u: c_uchar = 1;
    if (elseIfExpressionF(one_u) != e1u) {
        return 1;
    }
    var global_with_val: i32 = 0;
    var global_with_err: i32 = 1;
    if (global_with_val == 0) {
        var ee: i32 = 0;
        if (ee != 0) {
            return 1;
        }
    } else {
        return 1;
    }
    if (global_with_err == 0) {
        return 1;
    }
    var answer: i32 = 0;
    var truth: bool = true;
    if (truth) {
        answer = 42;
    }
    var e42: i32 = 42;
    if (answer != e42) {
        return 1;
    }
    var x: i32 = 0;
    var fflag: bool = false;
    x = if (fflag) { 1 } else { 2 };
    var e2i: i32 = 2;
    if (x != e2i) {
        return 1;
    }
    var bflag: bool = true;
    var y: i32 = if (bflag) { 1 } else { 2 };
    var e1i: i32 = 1;
    if (y != e1i) {
        return 1;
    }
    var fast: bool = true;
    var very_fast: bool = false;
    var num_frames: c_uint = if (fast) { 4 } else { 1 };
    var e4: c_uint = 4;
    if (num_frames != e4) {
        return 1;
    }
    var a: Foo = Foo { x: 1 };
    var bb: Foo = Foo { x: 1 };
    var th: bool = true;
    var cobj: Foo = if (th) { a } else { bb };
    a.x = 2;
    bb.x = 3;
    var e1x: i32 = 1;
    if (cobj.x != e1x) {
        return 1;
    }
    return 0;
}
