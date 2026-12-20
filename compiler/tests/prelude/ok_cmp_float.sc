// mode: run
// exit: 2
// q: Q94
// f64 and f32 satisfy PartialEq and PartialOrd (never Eq or Ord): `<`, `<=`
// and `==` work (prelude/floats.sc, generics.md §4).
fn main() -> i32 {
    const a: f64 = 1.0;
    const b: f64 = 2.0;
    if a == b {
        return 1;
    }
    if a < b {
        return 2;
    }
    const c: f32 = 1.0;
    const d: f32 = 2.0;
    if c <= d {
        return 3;
    }
    return 0;
}
