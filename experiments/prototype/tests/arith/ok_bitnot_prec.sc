// expect: ok
// spec 7.1 (Q104, Q134; G3): ~ is a prefix operator, `as` binds looser than prefix operators and
// tighter than `*`, a range index is postfix, and &a[i..j] is the shared slice a[i..j].
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: u8 = 5;
    if ~a != 250 {
        return 1;
    }
    var z: u32 = 0;
    if ~z != 4294967295 {
        return 2;
    }
    var s: i32 = 5;
    if ~s != -6 {
        return 3;
    }
    const w: u32 = ~a as u32;
    if w != 250 {
        return 4;
    }
    const m: u32 = a as u32 * 3;
    if m != 15 {
        return 5;
    }
    const v: i64 = -s as i64;
    if v != -5 {
        return 6;
    }
    var arr: [4]u8 = [4]u8{1, 2, 3, 4};
    const t: []u8 = &arr[1..3];
    if t.len != 2 {
        return 7;
    }
    if arr[1..4].len != 3 {
        return 8;
    }
    return 0;
}
