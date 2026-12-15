fn count_down(n: u32) -> u32 {
    match n {
        0 => { return 0; }
        default => { return count_down(n - 1); }
    }
}

law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;

comptime fn count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0 => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}

fn main() -> i32 {
    return count_down(10) as i32;
}