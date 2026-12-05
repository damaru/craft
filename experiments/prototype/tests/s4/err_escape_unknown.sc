// expect: invalid escape sequence
// spec 5: \q is not an escape; since G2 the lexer rejects it as E100, it is never copied to C
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: str = "a\q";
    return 0;
}
