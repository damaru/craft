// expect: ok
// R4-06 (spec 7.3): pointer compound assignment is allowed inside unsafe
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var xs: [3]i32 = [3]i32{1, 2, 3};
    var q: ptr i32 = raw_ptr(xs);
    unsafe {
        q += 1;
    }
    return 0;
}
