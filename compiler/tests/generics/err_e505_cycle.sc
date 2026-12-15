// expect: E505 line 7
// expect: E505 line 11
// q: Q94
// Prerequisite cycle: A requires B and B requires A (rules.md B.3, Q94);
// E505 names the cycle, and the satisfaction that rests on it fails too.
requirement A(T: type) where B(T) { }
requirement B(T: type) where A(T) { }

struct P { x: i32 }

satisfy A(P) where B(P) { }

fn main() -> i32 {
    return 0;
}
