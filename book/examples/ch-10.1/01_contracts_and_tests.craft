fn is_even(n: u8) -> bool {
    return (n % 2) == 0;
}

theorem double_is_even(n: u8) -> holds(is_even(n + n)) by test(all());

fn safe_div(a: u32, b: u32) -> u32
    requires(b != 0)
    ensures((r) => r <= a)
    by test(sample(10000))
{
    return a / b;
}

fn guarded(a: u32, b: u32) -> u32 {
    if b != 0 {
        return safe_div(a, b);
    }
    return 0;
}

fn main() -> i32 {
    return guarded(42, 7) as i32;
}