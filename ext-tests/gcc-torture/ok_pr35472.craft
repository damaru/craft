// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr35472.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline/noclone attributes are dropped. memset to
// c-note: zero becomes explicit zero initializers and zeroing loops
// c-note: (avoiding sizeof); the global p is renamed p_g. Field
// c-note: writes through ptr parameters and the *p struct copies go
// c-note: through copied locals inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct S_s {
    i: [16]i32
}
var p_g: ptr S_s = null;
fn foo(a: ptr S_s, b: ptr S_s) -> void {
    var ap: ptr S_s = a;
    unsafe {
        (*ap).i[0 as usize] = -1;
        p_g = b;
    }
}
fn test_fn() -> void {
    var a: S_s = S_s { i: [0, ..] };
    var b: S_s = S_s { i: [0, ..] };
    for (var ii: i32 = 0; ii < 16; ii += 1) {
        a.i[ii as usize] = 0;
        b.i[ii as usize] = 0;
    }
    foo((&a) as ptr S_s, (&b) as ptr S_s);
    var pg: ptr S_s = null;
    unsafe {
        pg = p_g;
        *pg = a;
        *pg = b;
    }
    if (b.i[0 as usize] != -1) {
        abort();
    }
}
fn main() -> i32 {
    test_fn();
    return 0;
}
