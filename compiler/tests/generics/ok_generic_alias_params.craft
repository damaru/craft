// mode: run
// q: Q156
// M4b B22 / ISS-675 #4: a generic type alias's own parameters are in scope
// in its target type.
type P2(A: type, B: type) = Option(A);

fn main() -> i32 {
    const x: P2(i32, bool) = Option.Some(1);
    return 0;
}
