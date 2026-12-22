// q: Q31 Q118
// The constant's initializer is checked when the array length demands the
// constant during pass 1, before the unit walk reaches its declaration.
struct Buf { a: [LEN]i32, }
const BASE: i32 = 3;
const LEN: i32 = BASE * 2;
fn f(b: Buf) -> i32 { return b.a.len as i32; }
