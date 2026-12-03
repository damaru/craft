// expect: counterexample: x = 0 (evaluation traps at line 5: division by zero)
// R4-07b: a law dividing by the domain variable is evaluated at x = 0 and reports the trap; no uninitialised read (ASan)
// R6-10: a trap in a law is a counterexample with its input (it was "could not be evaluated" before)
law l over i32 {
    10 / x < 100
}
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
