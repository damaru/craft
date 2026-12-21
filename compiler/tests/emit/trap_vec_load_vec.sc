// q: Q202
// flags: --simd=vector_size
// trap: index 9 out of range for length 16
fn main() -> i32 {
    var z: vec(f32, 8);
    var buf: [16]f32 = [..];
    const s: []f32 = buf[..];
    var i: usize = 9;
    const v: vec(f32, 8) = z.load(s, i);
    return v.reduce_add() as i32;
}
