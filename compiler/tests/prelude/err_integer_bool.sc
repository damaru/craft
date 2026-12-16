// expect: E505 line 10
// q: Q179
// bool is not an integer type: Integer(bool) has no satisfaction.
fn same(T: type, x: T) -> T where Integer(T) {
    return x;
}

fn main() -> i32 {
    const b: bool = true;
    const r: bool = same(bool, b);
    return 0;
}
