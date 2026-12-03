// expect: division by zero)
// counter: 0
// R6-10: a division by zero inside a law is a counterexample with its input
law z over u8 { (100 / x) >= 0 }

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
