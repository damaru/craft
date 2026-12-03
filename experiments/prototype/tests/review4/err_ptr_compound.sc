// expect: unsafe
// R4-06 (spec 7.3, Q34): compound assignment to a raw pointer outside unsafe is an error
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var xs: [4]i32 = [4]i32{1, 2, 3, 4};
    var q: ptr i32 = raw_ptr(xs);
    q += 1;
    return 0;
}
