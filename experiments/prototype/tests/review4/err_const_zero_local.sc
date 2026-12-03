// expect: by a constant zero
// R4-05 (spec 7.1): local constants that fold to zero through arithmetic are a constant zero divisor
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 5;
    const z: i32 = a - 5;
    return argc % z;
}
