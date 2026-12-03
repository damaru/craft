// expect: operator '*=' does not apply
// R5-09 (spec 7.3): *= on a pointer is not defined, even inside unsafe; it is a type error, not generated C
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var xs: [4]i32 = [4]i32{1, 2, 3, 4};
    var q: ptr i32 = raw_ptr(xs);
    unsafe {
        q *= 2;
    }
    return 0;
}
