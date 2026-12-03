// expect: division by a constant zero
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const z: i32 = 0;
    return 10 / z;
}
