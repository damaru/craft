// expect: unknown or malformed escape
// spec 5: \q is not an escape; it is an error, not copied to C
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: str = "a\q";
    return 0;
}
