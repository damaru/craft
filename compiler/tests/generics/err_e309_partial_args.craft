// expect: E309 line 7
// M4b B22: type arguments are all explicit or all omitted (Q109); passing
// one of two is E309.
fn two(T: type, U: type, a: T, b: U) -> i32 { return 0; }

fn main() -> i32 {
    const r: i32 = two(i32, 1, true);
    return r;
}
