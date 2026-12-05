fn div_pos(a: u32, b: u32) -> u32
    requires(b != 0)
    ensures((r) => r <= a)
    by test(sample(10000))
{
    return a / b;
}

fn safe_ratio(a: u32, b: u32) -> u32 {
    if b != 0 {
        return div_pos(a, b);
    }
    return 0;
}

fn main() -> i32 {
    return safe_ratio(42, 6) as i32;
}