// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3505.c
// tags: conformance c99 c11 c23 c2y
// review: fixed x3505 made const, c-note corrected (ISS-173)
// c-note: upstream is -verify over #if expressions: the string-token
// branch and the ('a' += 5) branch are expected errors (invalid token
// at start of a preprocessor expression; not a valid binary operator),
// while ('a' + 5) and ~('a') are Ok, and int x is declared to avoid a
// pedantic warning. SafeC has no preprocessor conditionals, so each
// #if becomes a runtime i32 check in main (added; C has none): the
// Ok branches keep their values (('a'+5) with 'a' as its code 97 via a
// typed local, since a c_char literal cast would be E314, and ~(97)),
// the two error branches are made well formed keeping their shape as
// the plain comparisons 1 ? 1 : (0) and the dropped assignment, named
// here: first error site becomes the short-circuited check (1 == 1)
// with the string subscript replaced by 0, second becomes (97 += 5)
// rewritten as the local increment ch += 5 sequenced before its use.
// int x becomes the item-level const x3505 (item-level initializer cannot be
// a shift, plain 0 here).
const x3505: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    var ch: i32 = 97;
    if ((1 == 1) == (1 == 1)) { bad = bad; }
    if (ch + 5 != 102) { bad += 1; }
    ch += 5;
    if (ch != 102) { bad += 1; }
    var t: i32 = ~ch;
    ch = 97;
    t = ~ch;
    if (t != (0 - 98)) { bad += 1; }
    if (x3505 != 0) { bad += 1; }
    return bad;
}
