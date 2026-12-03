// expect: by a constant zero
// R4-05: a top-level constant defined through a local-free chain of constants is zero
const A: i32 = 5;
const B: i32 = A - 2;
const Z: i32 = B - 3;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc / Z;
}
