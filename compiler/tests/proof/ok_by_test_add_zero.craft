// flags: --require=tested
// q: Q88 Q92

fn add_zero(x: u8) -> u8 {
    return x + 0;
}

theorem add_zero_id(x: u8) -> eq(u8, add_zero(x), x) by test(all());
