// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste16.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; #define cat(x,y) x##########y is resolved by
// c-note: hand: the run of ## tokens pastes ab and cd into the single
// c-note: identifier abcd, written out directly as &abcd. A bare
// c-note: pointer dereference/address translation uses bare &x as
// c-note: ptr T (no unsafe block; see TRANSLATION.md "Pointers").
var abcd: i32 = 0;
var p: ptr i32 = (&abcd) as ptr i32;
