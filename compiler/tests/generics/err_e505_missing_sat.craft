// expect: E505 line 12
// q: Q1
// Calling a `where Ord(T)` function with a type that satisfies no `Ord`.
struct P { x: i32 }

fn need(T: type, x: T) -> T where Ord(T) {
    return x;
}

fn main() -> i32 {
    var p: P = P { x: 1 };
    var q: P = need(P, p);
    return q.x;
}
