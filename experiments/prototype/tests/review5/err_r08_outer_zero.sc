// expect: division by a constant zero
// R5-08 (spec 7.1): d = a - 1 with the outer a = 1 is zero; a shadowing a = 2 inside the block must not hide that
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 1;
    const d: i32 = a - 1;
    if argc > 0 {
        const a: i32 = 2;
        return argc / d;
    }
    return 0;
}
