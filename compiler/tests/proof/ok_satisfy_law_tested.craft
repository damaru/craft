// mode: proof
// flags: --require=tested
// q: Q91
requirement Reflexive(T: type) {
    law refl(x: u8) -> x == x;
}

satisfy Reflexive(u8) {
    law refl by test(all());
}
