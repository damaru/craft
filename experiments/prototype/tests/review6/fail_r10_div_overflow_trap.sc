// expect: division overflow: MIN / -1 traps)
// counter: -128
// R6-10 (spec 7.1, Q34): a trap in a law is a counterexample with its input, not "could not be evaluated"
law d over i8 { x / (0 - 1) == 0 - x }

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
