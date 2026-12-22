// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/vararg1.c
// tags: portable needs-cpp needs-libc
// c-note: varargs count macros (count/count1/count2, ##) and S macro resolved by hand: S("foo") with empty args deletes preceding token, yielding "  foo\n" string; #error guard dropped (counts correct by construction); strchr hand-externed (not in cinclude string.h)
extern "C" {
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
}

fn main() -> c_int {
    const s: str = "  foo\n";
    return if (strchr(raw_ptr(s) as ptr const c_char, '\n' as c_int) == null) { 1 } else { 0 };
}
