// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-3-utf8.c
// tags: portable c99
// c-note: dg-do compile with -std=c99; token-pasting ## resolved by hand: paste(ª, Ա) splices the two UTF-8 identifier pieces into the single identifier ªԱ, so the declaration is int ªԱ = 3; SafeC has no UTF-8 identifiers, so the pasted name is spelled aA in ASCII with the same i32 initializer.
var aA: i32 = 3;
