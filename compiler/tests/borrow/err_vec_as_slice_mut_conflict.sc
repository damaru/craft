// q: Q57 Q139
// expect: E001 line 11
// Vec.as_slice_mut borrows the whole vector exclusively for the result
// lifetime, so reading the vector while the view is live is E001.
use vec = include(std/vec.sc);

fn main() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(1);
    var m = v.as_slice_mut();
    const x = v[0];
    m[0] = x;
    return m.len as i32;
}
