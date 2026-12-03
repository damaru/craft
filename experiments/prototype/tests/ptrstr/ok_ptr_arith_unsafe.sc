// exit: 0
// spec 7.3: inside unsafe, pointer arithmetic is allowed and has the operand's type
fn step(p: ptr i32) -> ptr i32 {
    unsafe {
        return p + 2;
    }
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return 0;
}
