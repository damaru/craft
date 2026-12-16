// q: Q156
// `Cell(W)` is well formed and `check(&w)` is a legal call because `Q(W)` is
// satisfied here; both `where` clauses are read from lib.sc's interface.
include("lib.sc");

struct W { x: i32 }

fn wg(a: ref(W)) -> bool { return a.x < 0; }

satisfy Q(W) { const g = wg; }

struct Holder { c: Cell(W) }

fn main() -> i32 {
    var w = W { x: 0 };
    if check(&w) { return 0; }
    return 1;
}
