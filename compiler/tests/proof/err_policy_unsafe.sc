// mode: proof
// flags: --require=assumed
// expect: E503 line 7
// q: Q46
unsafe fn raw_op(x: u8) -> u8 { return x; }

law no_unsafe(x: u8) -> raw_op(x) == x by assume("unsafe rejected by C.5");
