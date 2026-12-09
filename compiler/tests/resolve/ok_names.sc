const N: i32 = 3;
struct S { x: i32, y: [4]u8 }
fn f(a: i32) -> i32 { const b: i32 = a + N; return b; }
fn g() -> i32 { return f(N); }
