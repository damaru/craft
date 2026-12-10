// q: Q199
struct S { a: typeof(1), b: typeof('x') }

fn f(s: S) -> i32 { return s.a; }
