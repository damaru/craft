// The imported `comptime fn` body is restored from the interface and the private
// alias `Int` its signature names keeps its target across the boundary, so
// the quote resolves `make_int` at the definition site (ISS-130).
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    const y: i32 = d.make(9);
    return y;
}
