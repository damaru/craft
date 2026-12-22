// expect: E506 line 18
// q: Q95
// IntoIter is determining on its first argument: two satisfactions for one
// container, each with its own iterator type, overlap.
struct Cnt { n: i32 }
struct ItA { i: i32 }
struct ItB { i: i32 }

fn into_a(c: Cnt) -> ItA {
    return ItA { i: c.n };
}

fn into_b(c: Cnt) -> ItB {
    return ItB { i: c.n };
}

satisfy IntoIter(Cnt, ItA) { const into_iter = into_a; }
satisfy IntoIter(Cnt, ItB) { const into_iter = into_b; }
