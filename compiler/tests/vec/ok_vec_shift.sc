// q: Q202
// Shifts take a vector and a lane scalar, or two vectors of one type.
fn shl_lane(a: vec(i32, 4), n: i32) -> vec(i32, 4) { return a << n; }
fn shr_lane(a: vec(u64, 2), n: u8) -> vec(u64, 2) { return a >> n; }
fn shl_vec(a: vec(i32, 4), b: vec(i32, 4)) -> vec(i32, 4) { return a << b; }
fn shr_vec(a: vec(u8, 16), b: vec(u8, 16)) -> vec(u8, 16) { return a >> b; }
