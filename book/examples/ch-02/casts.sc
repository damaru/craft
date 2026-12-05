fn widen_and_wrap(a: u8, b: u8) -> (u8, i32) {
    const wrapped: u8 = a + b;
    const wide: i32 = (a as i32) + (b as i32);
    return (wrapped, wide);
}

fn main() -> i32 {
    const (w, full) = widen_and_wrap(200, 100);
    return full - (w as i32);
}