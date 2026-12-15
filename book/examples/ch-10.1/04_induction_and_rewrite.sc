fn add_rec(a: u32, b: u32) -> u32 {
    match a {
        0 => { return b; }
        default => { return 1 + add_rec(a - 1, b); }
    }
}

law add_rec_zero_right(a: u32) -> eq(u32, add_rec(a, 0), a) by proof;

comptime fn add_rec_zero_right(a: u32) -> eq(u32, add_rec(a, 0), a) {
    match a {
        0 => { return refl(); }
        default => {
            const ih = add_rec_zero_right(a - 1);
            return rewrite(ih, u32_one_plus_pred(a));
        }
    }
}

law u32_one_plus_pred(a: u32) -> eq(u32, 1 + (a - 1), a) by assume("wrapping two's-complement identity");

fn main() -> i32 {
    return add_rec(20, 22) as i32;
}