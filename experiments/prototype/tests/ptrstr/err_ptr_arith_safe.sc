// expect: requires an unsafe block
// spec 7.3: pointer arithmetic on a raw ptr outside unsafe is an error
fn step(p: ptr i32) -> ptr i32 {
    return p + 2;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return 0;
}
