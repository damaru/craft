// mode: proof
// flags: --require=proved-strict --judge
// q: Q90 Q91 Q95 Q96 Q198 Q-P1 Q-P2 Q-P3
fn id_u8(x: u8) -> u8 { return x; }

law id_u8_refl(x: u8) -> eq(u8, id_u8(x), x) by proof;
