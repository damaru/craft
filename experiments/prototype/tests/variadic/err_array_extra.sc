// expect: is not passed to a C variadic function
unsafe fn sum_ints(n: i32, ...) -> i32;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: [2]u8 = [2]u8{1, 2};
    unsafe {
        return sum_ints(1, a);
    }
}
