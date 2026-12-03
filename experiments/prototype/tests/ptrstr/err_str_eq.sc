// expect: does not apply to str
// Q35: == on str is an error; contents comparison is a library function, not an operator
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: str = "a";
    if s == "a" {
        return 1;
    }
    return 0;
}
