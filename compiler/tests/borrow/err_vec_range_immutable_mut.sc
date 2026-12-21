// q: Q139 Q57
// expect: E003 line 8
// An exclusive Vec range view needs an exclusive-capable place.
use vec = include(std/vec.sc);

fn main() -> i32 {
    const v: vec.Vec(i32) = vec.Vec(i32).new();
    var m = ^v[0..0];
    return m.len as i32;
}
