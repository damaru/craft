// q: Q202
// The mask methods: `all` and `any` test every or some lane, and `select`
// chooses between two vectors of the receiver's lane count.
fn bits(m: mask(4), n: mask(4), a: vec(f32, 4), b: vec(f32, 4)) -> bool {
    const v: vec(f32, 4) = m.select(a, b);
    return m.all() || n.any();
}
