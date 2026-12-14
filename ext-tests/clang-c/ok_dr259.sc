// source: refs/rust/src/llvm-project/clang/test/C/drs/dr259.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is a preprocessing-only (-E) FileCheck: the
// function-like macros m0() -> replacement and m1(x) -> begin x end
// invoked with empty argument lists m0() m1() expand to the token
// sequence begin end (m1's x expands to nothing). SafeC has no
// object-like/function-like preprocessing macros in this subset, so
// each macro becomes a plain fn returning the token descriptor
// (m0 -> 1 for replacement, m1 -> 2 for begin end with x dropped),
// and the expansion sequence is the two calls in order, checking
// both return their descriptor. main added (C has no program, only
// the expansion line).
fn m0() -> i32 { return 1; }
fn m1() -> i32 { return 2; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (m0() != 1) { bad += 1; }
    if (m1() != 2) { bad += 1; }
    return bad;
}
