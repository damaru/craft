// q: Q22
// m[0][1] indexes the element array of a [2][3]i32.
fn f() -> i32 {
    const m: [2][3]i32 = [[1, ..], [..]];
    const x: i32 = m[0][1];
    const y: i32 = m[1][2];
    return x + y;
}
