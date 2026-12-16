// q: Q94 Q140
// `==` and `<` on arrays: element-wise, lengths equal (prelude/cmp.sc).
fn main() -> i32 {
    const a: [2]i32 = [1, 2];
    const b: [2]i32 = [1, 3];
    if a == b {
        return 1;
    }
    if a < b {
        return 2;
    }
    return 0;
}
