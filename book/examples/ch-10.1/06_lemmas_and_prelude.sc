fn dbl(n: u32) -> u32 {
    return n + n;
}

law u32_add_zero(x: u32) -> eq(u32, x + 0, x) by assume("prelude identity");

law dbl_plus_zero(n: u32) -> eq(u32, dbl(n) + 0, n + n) by proof;

comptime fn dbl_plus_zero(n: u32) -> eq(u32, dbl(n) + 0, n + n) {
    const h = u32_add_zero(n + n);
    return rewrite(h, refl());
}

fn main() -> i32 {
    return dbl(21) as i32;
}