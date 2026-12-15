// expect: ok
// R5-07 (spec 4.1, 7.1, Q19): (m + m) / 2 on u8 is 72 at compile time and at run time
comptime fn ct_half() -> i32 {
    var m: u8 = 200;
    var h: u8 = (m + m) / 2;
    return h as i32;
}

fn rt_half(argc: i32) -> i32 {
    var m: u8 = 200;
    var h: u8 = (m + m) / 2;
    return h as i32;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: i32 = ct_half();
    if c != 72 {
        return 1;
    }
    if rt_half(argc) != 72 {
        return 2;
    }
    return argc - 1;
}
