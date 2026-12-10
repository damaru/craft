// q: Q146
struct S { a: i32, b: u64 }
fn f() -> usize {
    return sizeof(S) + alignof(S);
}
