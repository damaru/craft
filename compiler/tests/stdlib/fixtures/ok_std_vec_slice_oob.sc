// A Vec range index past len traps at the range's source position.
use vec = include(std/vec.sc);
fn main() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(1);
    v.push(2);
    const r = v[1..4];
    return r.len as i32;
}
