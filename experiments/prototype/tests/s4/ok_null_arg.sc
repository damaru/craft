// exit: 1
// spec 4.2: null has type ptr(T) and may be passed to a foreign ptr parameter.
unsafe fn is_null(p: ptr u8) -> i32;

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    unsafe {
        return is_null(null);
    }
}
