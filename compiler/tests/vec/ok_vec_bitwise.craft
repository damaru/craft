// q: Q202
// Bitwise operators on integer vectors, and the same operators on masks,
// where `!`, `&&` and `||` are lane-wise bitwise forms.
fn andvec(a: vec(i32, 4), b: vec(i32, 4)) -> vec(i32, 4) {
    return (a & b) | (a ^ b);
}
fn notvec(a: vec(i32, 4)) -> vec(i32, 4) { return ~a; }
fn andmask(a: mask(4), b: mask(4)) -> mask(4) {
    return (a & b) | ~(a ^ b);
}
fn landmask(a: mask(4), b: mask(4)) -> mask(4) { return a && b; }
fn lormask(a: mask(4), b: mask(4)) -> mask(4) { return a || b; }
fn notmask(a: mask(4)) -> mask(4) { return !a; }
