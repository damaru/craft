// expect: ok
// R4-21: a string literal is lowered without leaking the byte buffer (run by the ASan build of the compiler)
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: str = "a\tb\"c\\";
    const t: str = "xyz";
    return argc - 1;
}
