// expect: overflow
// R5-07 (spec 7.1, 14.2): MIN / -1 at compile time must not be silently wrong; it is rejected or traps, as at run time
comptime fn ct_mindiv() -> i32 {
    var m: i32 = -2147483648;
    return m / -1;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: i32 = ct_mindiv();
    return c + argc;
}
