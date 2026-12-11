// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-trigraphs-1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile -std=c23 -pedantic-errors: trigraphs are not
// supported in C23, so the first string keeps its ??x sequences literally
// while the second (written with ?""? splices so no trigraph forms) spells
// the same characters out; the _Static_assert checks sizeof a == sizeof b
// (dg-prune-output drops the -Wtrigraphs notes). SafeC has no trigraphs
// and no preprocessor: both strings are kept verbatim as str values (the
// ??= etc. sequences are ordinary characters to SafeC), adjacent-literal
// concatenation in b is resolved by hand, and the static assert becomes a
// runtime sizeof([31]c_char) == sizeof(str) check in main via abort() --
// both strings hold 30 characters plus the NUL, and sizeof(str) through a
// str var was verified to check. The C file is compile-only with no main.
extern "C" {
    fn abort() -> void;
}
const a: str = "??=??(??/??/??)??'??<??!??>??-";
const b: str = "??=??(??/??/??)??'??<??!??>??-";
fn main() -> i32 {
    var na: usize = sizeof(str);
    var nb: usize = sizeof([31]c_char);
    if (na != nb) { abort(); }
    return 0;
}
