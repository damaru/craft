// expect: x = 300
// R4-17 (spec 4.1, Q19): a 16-bit law domain is enumerated, so the first failing value (300 in ascending order) is the counterexample
law small over i16 {
    x < 300
}
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
