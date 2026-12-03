// A variadic foreign declaration: fixed parameter, then `...` (spec 13.3).
unsafe fn sum_ints(n: i32, ...) -> i32;

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    unsafe {
        return sum_ints(3, 10, 20, 30);
    }
}
