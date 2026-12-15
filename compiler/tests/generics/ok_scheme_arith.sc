// q: Q99
// M4b B25 / ISS-675 #5: a private inferred function whose body applies an
// arithmetic operator to an unconstrained parameter gets the operator's
// requirement (`Add(T)`, ...) as an inferred constraint (type-inference.md
// §5); the numeric primitives answer it inline, and a non-numeric type is
// rejected at the call (err_e505_scheme_arith).
fn double(x) { return x + x; }
fn square(x) { return x * x; }
fn inc(x) { return x + 1; }

fn main() -> i32 {
    const a: i32 = double(3);
    const b: f64 = double(1.5);
    const c: i32 = square(4);
    const d: i32 = inc(5);
    return a + c + d;
}
