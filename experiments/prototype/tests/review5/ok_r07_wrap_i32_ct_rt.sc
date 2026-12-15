// expect: ok
// R5-07 (spec 4.1, Q19): i32 MAX + 1 wraps to MIN before the comparison, at compile time and at run time
comptime fn ct_neg() -> i32 {
    var m: i32 = 2147483647;
    if m + 1 < 0 {
        return 1;
    }
    return 0;
}

fn rt_neg(argc: i32) -> i32 {
    var m: i32 = 2147483647;
    if m + 1 < 0 {
        return 1;
    }
    return 0;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: i32 = ct_neg();
    if c != 1 {
        return 1;
    }
    if rt_neg(argc) != 1 {
        return 2;
    }
    return argc - 1;
}
