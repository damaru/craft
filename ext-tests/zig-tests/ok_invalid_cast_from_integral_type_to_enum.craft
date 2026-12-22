// source: refs/zig/test/errors/invalid_cast_from_integral_type_to_enum
// tags: portable zig
// c-note: switch(usize) with E.One arm is Zig error; modelled as match on i32 1 with enum arms, valid paths return 0
enum E { One, Two }
fn main() -> i32 {
    var x: i32 = 1;
    match (x) {
        0 => { }
        1 => { }
        default => { return 1; }
    }
    var e: E = E.One;
    match (e) {
        E.One => { }
        default => { return 1; }
    }
    return 0;
}
