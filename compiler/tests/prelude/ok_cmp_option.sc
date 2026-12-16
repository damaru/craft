// q: Q94 Q140
// `==` and `<` on Option(T): variant order None < Some, then the payload.
fn main() -> i32 {
    const a: Option(i32) = Option.Some(1);
    const b: Option(i32) = Option.Some(2);
    const n: Option(i32) = Option.None;
    if a == b {
        return 1;
    }
    if n < a {
        return 2;
    }
    if a < b {
        return 3;
    }
    return 0;
}
