// expect: E505 line 21
// q: Q94
// A satisfaction's `where` prerequisite is unsatisfied:
// `satisfy Has(P) where Ord(P)` with no `Ord(P)` for P.
requirement Has(T: type) {
    fn get(self: ref(T)) -> i32;
}

struct P { x: i32 }

fn p_get(self: ref(P)) -> i32 { return self.x; }

satisfy Has(P) where Ord(P) { const get = p_get; }

fn need(T: type, x: T) -> T where Has(T) {
    return x;
}

fn main() -> i32 {
    var p: P = P { x: 1 };
    var q: P = need(P, p);
    return q.x;
}
