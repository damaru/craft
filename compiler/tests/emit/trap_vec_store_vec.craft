// q: Q202
// flags: --simd=vector_size
// trap: index 10 out of range for length 16
fn main() -> i32 {
    var z: vec(f32, 8);
    var buf: [16]f32 = [..];
    var i: usize = 10;
    z.store(^buf[0..16], i, z);
    return 0;
}
