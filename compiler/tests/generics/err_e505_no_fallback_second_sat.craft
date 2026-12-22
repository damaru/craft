// expect: E505 line 19
// q: Q94
// A type satisfying PartialOrd but not Eq cannot satisfy Ord: `Ord` implies
// `Eq` (and `PartialOrd`), and there is no fallback when a prerequisite is
// missing.
struct P { x: i32 }

fn p_lt(a: ref(P), b: ref(P)) -> bool { return a.x < b.x; }
fn p_le(a: ref(P), b: ref(P)) -> bool { return a.x <= b.x; }

satisfy PartialOrd(P) { const lt = p_lt; const le = p_le; }

fn need(T: type, x: T) -> T where Ord(T) {
    return x;
}

fn main() -> i32 {
    var p: P = P { x: 1 };
    var q: P = need(P, p);
    return q.x;
}
