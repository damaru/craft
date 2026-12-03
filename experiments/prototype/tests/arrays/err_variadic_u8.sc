// expect: is not passed to a C variadic function
// Q35: a u8 extra argument is not one of i32, u32, i64, u64, f64 or a pointer
unsafe fn sum_ints(n: i32, ...) -> i32;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var small: u8 = 3;
    unsafe {
        return sum_ints(1, small);
    }
}
