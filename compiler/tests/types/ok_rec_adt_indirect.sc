// q: Q190
// An indirection breaks the cycle: own, gc, ref, mut, ptr and a slice store a
// pointer, so the value has a finite size and the declaration is accepted.
// The enum is the recursive-list shape of spec/lib/errobj.md, through own.
struct Node {
    next: own(Node),
    prev: ref(Node),
    keeper: gc(Node),
    table: []Node,
}
enum Expr { Lit(i32), Add(own(Expr)) }
fn main() -> i32 {
    var e: Expr = Expr.Lit(1);
    return 0;
}
