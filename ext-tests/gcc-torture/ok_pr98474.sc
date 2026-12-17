// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98474.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: the __SIZEOF_INT128__ branch is replaced by the source's
// c-note: own #else branch (unsigned long long, N = 32): SafeC has no
// c-note: __int128 type, and the checked behaviour is the same at the
// c-note: smaller width. noipa is dropped; N + 1 is the literal 33.
type T = c_ulonglong;
const N: i32 = 32;
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr T) -> void {
    unsafe {
        var xp: ptr T = x;
        *xp += (1 as T) << 33;
    }
}
fn main() -> i32 {
    var a: T = (1 as T) << 33;
    var b: T = a;
    foo((&b) as ptr T);
    var n: T = b;
    while (n >= a) {
        n -= a;
    }
    var hi: i32 = (n >> N) as i32;
    if (hi != 0) {
        abort();
    }
    return 0;
}
