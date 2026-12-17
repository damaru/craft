// q: Q124
// Q124: a match guard is read-only: it sees a by-value binding as a shared
// borrow, and the arm body runs only after the guard succeeds.
fn f(o: Option(i32)) -> i32 {
    match o {
        Option.Some(v) if v > 0 => { return v; }
        Option.Some(v) => { return 0 - v; }
        Option.None => { return 0; }
    }
}

fn main() -> i32 {
    return f(Option.Some(1)) + f(Option.Some(-2)) + f(Option.None);
}
