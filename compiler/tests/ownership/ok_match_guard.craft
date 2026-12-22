// q: Q124
// Q124: a match guard is read-only: it sees a by-value binding as a shared
// borrow, and the arm body runs only after the guard succeeds.  A
// short-circuit condition in the guard evaluates its right operand in its
// own temporary scope.
pragma(no_copy)
struct Inner {
    x: i32,
}

struct Pair {
    a: Inner,
    b: Inner,
}

fn f(o: Option(i32)) -> i32 {
    match o {
        Option.Some(v) if v > 0 => { return v; }
        Option.Some(v) => { return 0 - v; }
        Option.None => { return 0; }
    }
}

fn g(p: Pair, c: bool) -> i32 {
    match p {
        Pair { a, .. } if c && a.x > 0 => { return a.x; }
        Pair { a, b } => { return a.x + b.x; }
    }
}

fn main() -> i32 {
    return f(Option.Some(1)) + f(Option.Some(-2)) + f(Option.None) +
           g(Pair { a: Inner { x: 1 }, b: Inner { x: 2 } }, true) +
           g(Pair { a: Inner { x: 3 }, b: Inner { x: 4 } }, false);
}
