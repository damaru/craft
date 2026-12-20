// source: refs/c-testsuite/tests/single-exec/00188.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: #include test
// run: b
// run: g
// run: i
// run: p
// run: r
// c-note: the #if/#ifdef/#ifndef chain is resolved by hand for the C99
// configuration: the outer #if 1 takes its first branch and its inner
// #if 0 the else (b); the next #if 0 takes its else and the inner #if 1
// the first branch (g); DEF is defined, so the nested #ifdefs print i and,
// through the #ifndef DEF else chain, p; ONE is 1 and ZERO is 0, so the
// last chain prints r
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var r1: c_int = printf("#include test\n");
    var r2: c_int = printf("b\n");
    var r3: c_int = printf("g\n");
    var r4: c_int = printf("i\n");
    var r5: c_int = printf("p\n");
    var r6: c_int = printf("r\n");
    return 0;
} }
