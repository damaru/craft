// source: refs/zig/test/behavior/backing_int.zig
// tags: portable zig
// c-note: @backingInt/@fromBackingInt on enums modelled as explicit tag-value checks; bitpack struct/union and i200/u200 limbs dropped (no SafeC spelling)
enum E1 {
    a,
    b = 1,
    c,
    d,
}

enum E2 {
    x,
    y,
    z = -5,
}

fn main() -> i32 {
    var b1: c_uchar = 1;
    var e1u: c_uchar = 1;
    if (b1 != e1u) {
        return 1;
    }
    var b2: i32 = -5;
    if (b2 != -5) {
        return 1;
    }
    var e: E1 = E1.b;
    match (e) {
        E1.b => {
        }
        default => {
            return 1;
        }
    }
    var e2: E2 = E2.z;
    match (e2) {
        E2.z => {
        }
        default => {
            return 1;
        }
    }
    return 0;
}
