// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr98407.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the flexible array tail b[] is omitted (C sizeof is just
// c-note: the int member); __builtin_memcmp is spelled as a plain
// c-note: extern memcmp over the same bytes.
struct S { a: i32 }
const c: S = S { a: 0 };
const d: S = S { a: 0 };
extern "C" {
    fn memcmp(s1: ptr const void, s2: ptr const void, n: usize) -> i32;
}
fn foo() -> i32 {
    unsafe {
        return memcmp((&c) as ptr const void, (&d) as ptr const void, sizeof(S));
    }
}
