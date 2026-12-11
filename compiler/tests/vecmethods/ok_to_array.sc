// q: Q202
// `to_array` turns a vector into the array of its lanes.
fn to_arr(a: vec(i32, 4), b: vec(f32, 8)) -> [4]i32 {
    const f: [8]f32 = b.to_array();
    return a.to_array();
}
