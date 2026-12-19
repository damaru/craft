// mode: proof
// flags: --require=assumed
// expect: E603 line 5
// q: Q46
law no_floats(x: f64) -> x == x by assume("float rejected by C.5");
