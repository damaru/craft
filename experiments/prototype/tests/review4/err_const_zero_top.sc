// expect: by a constant zero
// R4-05 (spec 7.1): a top-level constant that folds to zero through arithmetic is a constant zero divisor
const A: i32 = 5;
const Z: i32 = A - 5;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc % Z;
}
