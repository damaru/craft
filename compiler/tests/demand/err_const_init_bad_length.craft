// expect: E300 line 5 col 17
// expect: E300 line 6 col 18
// The array length demands LEN while Buf's type is resolved; LEN's
// initializer has the wrong type for its declared type.
struct Buf { a: [LEN]i32, }
const LEN: i32 = true;
fn f(b: Buf) -> i32 { return b.a.len as i32; }
