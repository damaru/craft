// q: Q175
// An alias is transparent for associated-function lookup.
struct P { x: i32 }
type Q = P;
fn P.get(self: &P) -> i32 { return self.x; }
fn f(q: Q) -> i32 { return Q.get(&q); }
