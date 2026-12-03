unsafe fn sum_ints(n: i32, ...) -> i32;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    unsafe {
        return sum_ints(2, 1, 2) + sum_ints(0);
    }
}
