// skip: M4b B18 (generics check not wired yet)
// M4b B02: the stage's smoke test. One generic function
// `max(T: type, a: T, b: T) -> T where Ord(T)` (spec/lib/math.md:91, the
// prelude's `Ord` satisfaction for i32 is in prelude/laws.sc) called with
// `i32`; the type argument is passed as a leading argument, as in
// `Vec(usize).new()` (spec/examples/map.sc). The runner has no `xfail`, so the
// file carries `skip:` until B18's gen_check_unit makes it pass; B18 removes
// the skip.

fn max(T: type, a: T, b: T) -> T where Ord(T) {
    if a < b {
        return b;
    }
    return a;
}

fn main() -> i32 {
    var a: i32 = 3;
    var b: i32 = 7;
    var m: i32 = max(i32, a, b);

    if m != 7 {
        return 1;
    }
    return 0;
}
