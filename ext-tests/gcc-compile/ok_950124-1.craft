// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950124-1.c
// tags: portable c89
// c-note: g and h are implicit declarations normalised to extern
// c-note: i32-returning functions. The do-while(1) in the else branch
// c-note: is unwrapped (its return exits; the break is dead).
extern "C" {
    fn g() -> i32;
    fn h() -> i32;
}
fn f() -> i32 {
    if (g() != 0) {
        h();
    } else {
        return 0;
    }
    return 1;
}
