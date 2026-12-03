// expect: ok
// R5-08 (spec 6.2, 7.1): d = a - 1 with the outer a = 2 is 1, not zero; a shadowing a = 1 inside the block must not change the proof
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 2;
    const d: i32 = a - 1;
    if argc > 0 {
        const a: i32 = 1;
        if argc / d != 1 {
            return 2;
        }
    }
    return argc - 1;
}
