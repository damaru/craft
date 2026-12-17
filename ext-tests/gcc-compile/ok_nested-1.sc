// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/nested-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the GNU nested function is lifted to item level taking
// c-note: the struct by value (SafeC has no nested functions or
// c-note: trampolines); the dg trampolines requirement is dropped
// c-note: with the lift. The VLA field b[argc] is concretised to
// c-note: [1]c_char (argc is a run-time main parameter). The struct
// c-note: tag s becomes s_v. __SIZE_TYPE__ is dropped (usize is
// c-note: used by the library calls). printf and memset come from
// c-note: cinclude stdio.h/string.h; the bar prototype becomes an
// c-note: extern "C" declaration taking the lifted function type.
use io = cinclude("stdio.h");
use st = cinclude("string.h");
struct s_v {
    a: i32,
    b: [1]c_char
}
extern "C" {
    fn bar(f: (s_v) -> i32, n: i32, p: ptr void) -> i32;
}
fn nested_lifted(x: s_v) -> i32 {
    return x.a + (sizeof(s_v) as i32);
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var t: s_v = s_v { a: 0, b: [0, ..] };
    st.memset((&t) as ptr void, 0, sizeof(s_v));
    t.a = 123;
    io.printf("%d\n", bar(nested_lifted, argc, (&t) as ptr void));
    return 0;
}
