// expect: E505 line 10
// q: Q179
// f64 is not an integer type: Integer(f64) has no satisfaction.
fn same(T: type, x: T) -> T where Integer(T) {
    return x;
}

fn main() -> i32 {
    const f: f64 = 1.0;
    const r: f64 = same(f64, f);
    return 0;
}
