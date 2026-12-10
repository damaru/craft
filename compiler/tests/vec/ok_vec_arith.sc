// q: Q202
// Lane-wise arithmetic on float and integer vectors; `%` and unary minus
// follow the integer rules.
fn addf(a: vec(f32, 8), b: vec(f32, 8)) -> vec(f32, 8) { return a + b; }
fn subf(a: vec(f32, 8), b: vec(f32, 8)) -> vec(f32, 8) { return a - b; }
fn mulf(a: vec(f32, 8), b: vec(f32, 8)) -> vec(f32, 8) { return a * b; }
fn divf(a: vec(f32, 8), b: vec(f32, 8)) -> vec(f32, 8) { return a / b; }
fn negf(a: vec(f32, 8)) -> vec(f32, 8) { return -a; }
fn addi(a: vec(i32, 4), b: vec(i32, 4)) -> vec(i32, 4) {
    return (a + b) - b * a / b;
}
fn remi(a: vec(i32, 4), b: vec(i32, 4)) -> vec(i32, 4) { return a % b; }
fn negi(a: vec(i32, 4)) -> vec(i32, 4) { return -a; }
