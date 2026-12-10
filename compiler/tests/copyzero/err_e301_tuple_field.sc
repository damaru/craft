// expect: E301 line 5 col 24
// q: Q29 Q38 Q52 Q108
struct S { t: (own(i32), i32), x: i32 }

fn f() -> S { return S { x: 1 }; }
