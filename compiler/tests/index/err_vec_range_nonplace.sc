// q: Q139
// expect: E306 line 11
// A Vec value returned by a call is not a place, so range indexing it is E306.
use vec = include(std/vec.sc);

fn make() -> vec.Vec(i32) {
    return vec.Vec(i32).new();
}

fn main() -> i32 {
    const r = make()[0..0];
    return r.len as i32;
}
