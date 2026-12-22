// expect: E200 line 10 col 17
// q: Q23 Q58
// ISS-216: a method call on a raw pointer outside `unsafe` is the same E200
// as inside; it is not an implicit dereference that E400 could gate.
struct S { x: i32 }
fn S.get(self: &S) -> i32 { return self.x; }
fn main() -> i32 {
    var s: S = S { x: 1 };
    var p: ptr(S) = (&s) as ptr(S);
    return p.get();
}
