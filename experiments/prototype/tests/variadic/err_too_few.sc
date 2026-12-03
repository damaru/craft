// expect: expects at least 1 argument(s), got 0
unsafe fn sum_ints(n: i32, ...) -> i32;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    unsafe {
        return sum_ints();
    }
}
