// q: Q118
// Nested item types are demanded re-entrantly while the outer type is still
// being resolved: Outer's field demands Inner, whose own array length demands
// LEN, all inside the expansion pass and before the unit walk reaches them.
struct Inner { a: [LEN]i32, }
struct Outer { i: Inner, b: [LEN]i32, }
const LEN: i32 = 2;
fn f(o: Outer) -> i32 { return o.b.len as i32; }
