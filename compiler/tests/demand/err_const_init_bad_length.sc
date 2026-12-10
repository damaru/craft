// expect: E300 line 2 col 16
// xfail: safec aborts in hir_verify_core ("reachable expression kind 9 has no type") instead of reporting a type error in the const initializer demanded by the array length
// The array length demands LEN while Buf's type is resolved; LEN's
// initializer has the wrong type for its declared type.
struct Buf { a: [LEN]i32, }
const LEN: i32 = true;
fn f(b: Buf) -> i32 { return b.a.len as i32; }
