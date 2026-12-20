// flags: --require=tested
// expect: E500 line 5
// q: Q88
fn id_u32(x: u32) -> u32 { return x; }
theorem bad_all(x: u32) -> eq(u32, id_u32(x), x) by test(all());
