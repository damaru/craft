// q: Q94 Q140
// `==` and `<` on shared slices: element-wise PartialEq and content order
// (prelude/cmp.sc, generics.md §4).
fn main() -> i32 {
    const a: [4]i32 = [1, 2, 3, 4];
    const b: [4]i32 = [1, 2, 3, 4];
    const s: []i32 = a[0..4];
    const t: []i32 = b[0..4];
    var n: i32 = 0;
    if s == t {
        n = n + 1;
    }
    if s < t {
        n = n + 1;
    }
    if s <= t {
        n = n + 1;
    }
    return n;
}
