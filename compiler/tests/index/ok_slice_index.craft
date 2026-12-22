// q: Q22 Q77
// A shared slice and a slice_mut (inferred from an exclusive range index)
// both index by an integer.
fn f(a: [4]i32, i: i32) -> i32 {
    const s: []i32 = a[0..2];
    const x: i32 = s[i];
    var t: [4]i32 = [1, 2, ..];
    var m = ^t[0..2];
    const y: i32 = m[i];
    return x + y;
}
