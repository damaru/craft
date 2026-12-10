// expect: E301 line 4 col 35
// q: Q44 Q52 Q108 Q164
fn f() -> usize {
    const a: [2](own(i32), i32) = [..];
    return a.len;
}
