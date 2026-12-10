// expect: E301 line 6 col 24
// q: Q29 Q38 Q52
struct N { p: own(i32) }
struct S { n: N, x: i32 }

fn f() -> S { return S { x: 1 }; }
