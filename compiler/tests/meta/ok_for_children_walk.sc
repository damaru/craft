// mode: run
// exit: 6
// ISS-661: a nested walk.  `quote { (1 + 2) * 3 }` has children
// [group, *, 3]; the group holds [1, +, 2].  walk counts every node it
// visits and recurses into each child: 3 at the top level, plus the
// group's 3 children = 6.  Before the fix the top-level loop ran zero
// iterations and this returned 0.
use m = include("../../std/meta.sc");

comptime fn walk(t: token) -> i32 {
    var n: i32 = 0;
    for c in m.children(t) {
        n = n + 1;
        n = n + walk(c);
    }
    return n;
}

const N: i32 = walk(quote { (1 + 2) * 3 });

fn main() -> i32 { return N; }
