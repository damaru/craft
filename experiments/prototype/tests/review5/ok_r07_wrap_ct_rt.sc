// expect: ok
// R5-07 (spec 4.1, Q19): u8 m + m wraps to 144 before the comparison, both at compile time and at run time
comptime fn ct_cmp() -> i32 {
    var m: u8 = 200;
    if m + m < 200 {
        return 1;
    }
    return 0;
}

fn rt_cmp(argc: i32) -> i32 {
    var m: u8 = 200;
    if m + m < 200 {
        return 1;
    }
    return 0;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: i32 = ct_cmp();
    if c != 1 {
        return 1;
    }
    if rt_cmp(argc) != 1 {
        return 2;
    }
    return argc - 1;
}
