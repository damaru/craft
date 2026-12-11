// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c2y-counter-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run test of the __COUNTER__ predefined macro, hand-expanded
// below (SafeC has no preprocessor). __COUNTER__ starts at 0 and increments
// by one on each expansion, with the usual argument rules: A(__COUNTER__)
// expands its argument once before substitution, so A is 0 + 0 and the
// static_assert holds; B's parameter is unused, so B(__COUNTER__) does not
// expand it and the next value is still 1; C's __VA_OPT__() consumes its
// variadic argument once, so the following static_assert sees 3; D(__COUNTER__)
// consumes its argument once and __VA_OPT__(a) yields "a", giving int a = 1,
// with the next static_assert at 5; E stringifies its argument unexpanded,
// giving b = "__COUNTER__"; F pastes its argument unexpanded, giving the
// identifier a__COUNTER__ = 2; the next static_assert is at 6; G pastes its
// argument unexpanded on the left (b__COUNTER__) but expands it on the right,
// giving b__COUNTER__ = 7, with the next static_assert at 8; the #if test
// expands __COUNTER__ twice (9 and 10), so 9 + 1 == 10 + 0 and no #error
// fires, and the last static_assert sees 11. The static_asserts were dropped
// (their values are fixed by the hand expansion); main's runtime checks are
// kept verbatim, with str passed as raw_ptr(b) as ptr const c_char.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const a: i32 = 1;
const b: str = "__COUNTER__";
const a__COUNTER__: i32 = 2;
const b__COUNTER__: i32 = 7;
const bexp: str = "__COUNTER__";
fn main() -> i32 {
    if (a != 1 || strcmp(raw_ptr(b) as ptr const c_char, raw_ptr(bexp) as ptr const c_char) != 0 || a__COUNTER__ != 2 || b__COUNTER__ != 7) {
        abort();
    }
    return 0;
}
