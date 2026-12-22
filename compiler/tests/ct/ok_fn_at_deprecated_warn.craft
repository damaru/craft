// ISS-654: deprecated `fn @name` alias emits a deprecation warning.
// warn: E000 line 4

fn @legacy_double(x: i32) -> i32 {
    return x * 2;
}

const V: i32 = legacy_double(21);

fn main() -> i32 {
    if V != 42 { return 1; }
    0
}
