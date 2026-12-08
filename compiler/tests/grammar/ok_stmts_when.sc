// grammar.md 2.10: when as a statement, with else when (parse only: --dump would expand it).
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: i32 = 0;
    when (1 == 2) {
        a = 1;
    } else when (1 == 1) {
        a = 2;
    } else {
        a = 3;
    }
    return a;
}
