// source: refs/zig/test/behavior/select.zig
// tags: portable zig
// c-note: @select vector lanes modelled as scalar masked conditionals; vector/float-lane and empty-vector cases dropped, no SafeC vector spelling
fn main() -> i32 {
    var m0: bool = true;
    var m1: bool = false;
    var m2: bool = true;
    var m3: bool = false;
    var r0: i32 = if (m0) { -1 } else { -5 };
    var r1: i32 = if (m1) { 4 } else { 1 };
    var r2: i32 = if (m2) { 999 } else { 0 };
    var r3: i32 = if (m3) { -31 } else { 1234 };
    if (r0 != -1) {
        return 1;
    }
    if (r1 != 1) {
        return 1;
    }
    if (r2 != 999) {
        return 1;
    }
    if (r3 != 1234) {
        return 1;
    }
    var x3: bool = true;
    var y3: i32 = -3381;
    var z3: i32 = 9993;
    var s3: i32 = if (x3) { y3 } else { z3 };
    if (s3 != -3381) {
        return 1;
    }
    return 0;
}
