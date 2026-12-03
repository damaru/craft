// expect: law 'shl_grows' does not hold
// counter: 128
// R6-05 (spec 4.1, 7.1): (x << 1) >= x wraps at u8; the first failing case is 128 (256 wraps to 0).
law shl_grows over u8 {
    (x << 1) >= x
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
