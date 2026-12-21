// q: Q57 Q139
// expect: E001 line 11
// Vec.as_slice borrows the whole vector; growing it while the view is live
// is E001.
use vec = include(std/vec.sc);

fn main() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(1);
    const s = v.as_slice();
    v.push(2);
    return s.len as i32;
}
