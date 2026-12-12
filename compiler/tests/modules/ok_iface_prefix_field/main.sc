// ISS-146 (prefix-type serialisation): reading the interface of `dep.sc` must
// rebuild `ptr const c_char`.  While the writer emitted
// (anon (const (prim c_char)) (const (prim c_char))) the reader produced a
// def-less HT_NAME that ty_ctor cannot build, so the field had no type at all.
use d = include("dep.sc");

fn first(x: d.P) -> ptr const c_char {
    return x.p;
}

fn main() -> i32 {
    return 0;
}
