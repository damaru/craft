// q: Q94 Q140
// `==` and `<` on Result(T, E): variant order Ok < Err, then the payload.
fn main() -> i32 {
    const a: Result(i32, i32) = Ok(1);
    const b: Result(i32, i32) = Err(1);
    if a == b {
        return 1;
    }
    if a < b {
        return 2;
    }
    return 0;
}
