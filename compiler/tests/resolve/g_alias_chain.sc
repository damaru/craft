// q: Q175
struct S { x: i32 }
type A = S;
type B = A;
fn f(v: B) -> i32 { return v.x; }
