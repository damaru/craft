// mode: proof
// flags: --require=assumed
// expect: E609 line 5
// q: Q46
law no_abs_sizeof(x: u8) -> sizeof(T) > 0 by assume("abstract sizeof rejected");
