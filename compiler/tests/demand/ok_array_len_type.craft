// q: Q22 Q118
// An array length is evaluated while the item type is resolved. `LEN` is
// declared after the struct, so its type (and value) are demanded out of
// declaration order during pass 1.
struct Buf { a: [LEN]i32, }
const LEN: i32 = 4;
fn f(b: Buf) -> i32 { return b.a.len as i32; }
