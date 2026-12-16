// q: Q94 Q140
// `==` and `<` on tuples, arities 2 to 8 (prelude/cmp.sc, Open question 9).
fn main() -> i32 {
    const a: (i32, i32, i32) = (1, 2, 3);
    const b: (i32, i32, i32) = (1, 2, 4);
    if a == b {
        return 1;
    }
    if a < b {
        return 2;
    }
    const c: (i32, i32, i32, i32, i32, i32, i32, i32) = (1, 2, 3, 4, 5, 6, 7, 8);
    const d: (i32, i32, i32, i32, i32, i32, i32, i32) = (1, 2, 3, 4, 5, 6, 7, 8);
    if c == d {
        return 3;
    }
    return 0;
}
