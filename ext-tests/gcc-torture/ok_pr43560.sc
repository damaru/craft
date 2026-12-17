// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43560.c
// tags: portable c89 needs-libc gcc-ext
// c-note: test is renamed ctest (test is reserved); the empty asm
// c-note: ("": "=r" (p) : "0" (&s)) is dropped and p is &s directly;
// c-note: the const global s becomes a var because ctest writes via
// c-note: xp, a local copy of the pointer parameter; s zero-filled.
struct S { a: i32, b: i32, c: [10]c_char }
var s: S = S { a: 0, b: 0, c: [0, ..] };
extern "C" {
    fn abort() -> void;
}
fn ctest(x: ptr S) -> void {
    var xp: ptr S = x;
    unsafe {
        while ((*xp).b > 1 && (*xp).c[(*xp).b - 1] == ('/' as c_char)) {
            (*xp).b -= 1;
            (*xp).c[(*xp).b] = 0;
        }
    }
}
fn main() -> i32 {
    var p: ptr S = null;
    unsafe {
        p = (&s) as ptr S;
    }
    ctest(p);
    return 0;
}
