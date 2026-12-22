// dump: hir
// q: Q22 Q139 Q25 Q51
// `a[i]` is `index array`; `a[i..j]` is a `view` yielding a slice.
fn f(a: [4]i32, i: i32, j: i32) -> i32 {
    const x: i32 = a[i];
    const s: []i32 = a[i..j];
    return x + s[0];
}
