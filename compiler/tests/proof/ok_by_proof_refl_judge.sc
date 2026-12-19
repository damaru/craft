// mode: proof
// flags: --require=proved-strict --judge
// q: Q91 Q95 Q96
fn id_u8(x: u8) -> u8 { return x; }

law id_u8_refl(x: u8) -> eq(u8, id_u8(x), x) by proof;
