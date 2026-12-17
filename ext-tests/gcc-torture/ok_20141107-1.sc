// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20141107-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: #define bool _Bool resolves to the SafeC bool type; c is a var
// c-note: parameter because C assigns to it; __builtin_memcpy(&d,&c,1) is
// c-note: rewritten as d = c as c_char via i32; __attribute__ dropped and
// c-note: __builtin_abort becomes abort(); bool ^ is done via i32.
extern "C" {
    fn abort() -> void;
}
fn f(a: i32, var c: bool) -> bool {
    if (a == 0) {
        c = !c;
    }
    return c;
}
fn checkf(a: i32, b: bool) -> void {
    var c1: bool = f(a, b);
    var d: c_char = (c1 as i32) as c_char;
    var rhs: i32 = ((a == 0) as i32) ^ (b as i32);
    if ((d as i32) != rhs) {
        abort();
    }
}
fn main() -> i32 {
    checkf(0, false);
    checkf(0, true);
    checkf(1, true);
    checkf(1, false);
    return 0;
}
