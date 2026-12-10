// expect: E301 line 4
// q: Q44 Q52 Q164
fn f() -> usize {
    const a: [2]ref(i32) = [..];
    return a.len;
}
