// expect: E608 line 8
// A field of a compile-time-only type makes the aggregate compile-time-only,
// so `sizeof(S)` is E608.  (Reading `s.b` of such a struct at run time is
// currently accepted: only the sizeof/alignof forms and function
// signatures check it -- recorded in the commit message.)
struct S { a: token, b: i32 }
fn main() -> i32 {
    const N: usize = sizeof(S);
    return 0;
}
