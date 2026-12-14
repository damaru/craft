// source: refs/zig/test/behavior/align.zig
// tags: portable zig
// c-note: alignment attributes and @alignCast/@alignOf type assertions dropped (no SafeC spelling); runtime value checks kept: addUnaligned sums, @alignCast increment, struct-with-pointer size vs usize
fn addUnaligned(a: c_uint, b: c_uint) -> c_uint {
    return a + b;
}

fn expects4(x: ptr c_uint) -> void {
    var p: ptr c_uint = x;
    var one: c_uint = 1;
    *p = *p + one;
}

fn expectsOnly1(x: ptr c_uint) -> void {
    expects4(x);
}

struct WithPtr {
    a: i32,
    p: ptr i32,
}

fn main() -> i32 {
    var foo: c_uchar = 100;
    var e100: c_uchar = 100;
    if (foo != e100) {
        return 1;
    }
    var a: c_uint = 3;
    var b: c_uint = 4;
    var e7: c_uint = 7;
    if (addUnaligned(a, b) != e7) {
        return 1;
    }
    var x: c_uint = 1;
    expectsOnly1((&x) as ptr c_uint);
    var e2: c_uint = 2;
    if (x != e2) {
        return 1;
    }
    if (sizeof(WithPtr) != sizeof(usize)) {
        return 1;
    }
    return 0;
}
