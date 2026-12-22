// dump: hir
// q: Q202
// vec(T, N) and mask(N) are Copy, so every read of a vec or mask local
// prints `copy`; both are Zeroable, so a struct literal may omit a vector
// field and an array literal may end in `..`.
struct Z {
    v: vec(f32, 8),
    m: mask(4),
    x: i32,
}
fn zero_struct() -> Z { return Z{ x: 1 }; }
fn zero_array() -> [2]vec(i32, 4) { return [..]; }
fn copies(a: vec(f32, 8), m: mask(4), b: vec(i32, 4)) -> vec(f32, 8) {
    const x = a;
    const y = a;
    const mm = m;
    const nn = m;
    const u = b;
    const w = b;
    return x;
}
