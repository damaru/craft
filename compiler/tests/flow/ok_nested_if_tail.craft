// mode: run
// exit: 2
// q: Q83
// ISS-722: a nested if-else at the end of a value-returning block is its tail.
fn f(a: i32, b: i32) -> i32 {
    return if a > 0 { 1 } else { if b > 0 { 2 } else { 3 } };
}

fn main() -> i32 {
    return f(0, 1);
}
