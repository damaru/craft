// expect: expression: (x + 1) * 2 == x * 2
// counter: -128
// R6-10: the law text keeps the parentheses that the AST needs
law d2 over i8 { (x + 1) * 2 == x * 2 }

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
