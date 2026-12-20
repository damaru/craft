// source: refs/c-testsuite/tests/single-exec/00202.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: jim: 21, bob: 42
// run: jim: 63
// c-note: P(jim,) pastes to "jim ; bob", so bob = P(jim,) *= 2 is the two
// statements bob = jim and bob *= 2; Q(+,)3 pastes to "60 + +3" (the
// macro's trailing + stays a separate token); SafeC has no unary plus, so
// 60 + +3 is written 60 + 3
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var bob: i32 = 0;
    var jim: i32 = 21;
    bob = jim;
    bob += 2;
    var r1: c_int = printf("jim: %d, bob: %d\n", jim, bob);
    jim = 60 + 3;
    var r2: c_int = printf("jim: %d\n", jim);
    return 0;
} }