// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr41919.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the assert macro becomes inline if/abort checks; the
// c-note: global address is loaded into a local in unsafe (item-
// c-note: level borrowing of a var global is E401) and the pointer
// c-note: comparisons use that local. In bar's call site, (s.f0 && 1)
// c-note: is sequenced to an i32 0/1, 0x99 ^ that is computed in i32
// c-note: and cast to c_schar (-104); the si2 * 2 is cast back.
extern "C" {
    fn abort() -> void;
}
struct S1_s {
    f0: c_schar
}
var g_23: i32 = 0;
fn foo() -> S1_s {
    var gp: ptr i32 = null;
    unsafe {
        gp = (&g_23) as ptr i32;
    }
    var l_100: ptr i32 = gp;
    var l_110: ptr ptr i32 = (&l_100) as ptr ptr i32;
    var l_128: S1_s = S1_s { f0: 1 };
    if (l_100 != gp) { abort(); }
    if (l_100 != gp) { abort(); }
    if (l_100 != gp) { abort(); }
    if (l_100 != gp) { abort(); }
    if (l_100 != gp) { abort(); }
    if (l_100 != gp) { abort(); }
    if (l_100 != gp) { abort(); }
    return l_128;
}
fn bar(si1: c_schar, si2: c_schar) -> c_schar {
    if (si1 <= 0) {
        return si1;
    }
    return (si2 * (2 as c_schar)) as c_schar;
}
fn main() -> i32 {
    var s: S1_s = foo();
    var flag: i32 = ((s.f0 != 0) as i32) & 1;
    var arg: i32 = 153 ^ flag;
    if (bar(arg as c_schar, 1) != ((0 - 104) as c_schar)) {
        abort();
    }
    return 0;
}
