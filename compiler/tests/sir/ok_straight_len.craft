// dump: sir
// q: Q164 Q56
// `.len` on an array, a slice and a str lowers to a length rvalue, not a
// field projection or a missing place.
fn lens(a: [4]i32, s: []i32, t: str) -> usize {
    const x: usize = a.len;
    const y: usize = s.len;
    const z: usize = t.len;
    return x + y + z;
}
