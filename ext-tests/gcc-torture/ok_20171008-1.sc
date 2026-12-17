// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20171008-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((aligned(4))) on struct S and the noclone/noinline
// c-note: attributes are dropped; char **p becomes ptr ptr c_char; the
// c-note: uninitialized c2 in C is zero-initialized here; *p read and the
// c-note: var global i write are in unsafe; __builtin_abort becomes abort().
extern "C" {
    fn abort() -> void;
}
struct S { c1: c_char, c2: c_char, c3: c_char, c4: c_char }
var i: i32 = 0;
fn bar(p: ptr ptr c_char) -> c_char {
    unsafe {
        i = 1;
    }
    return 0;
}
fn foo() -> S {
    var ret: S = S { c1: 0, c2: 0, c3: 0, c4: 0 };
    var r: c_char = 0;
    var s: c_char = 0;
    var c1v: c_char = 0;
    var c2v: c_char = 0;
    var p: ptr c_char = (&r) as ptr c_char;
    s = bar((&p) as ptr ptr c_char);
    if (s != 0) {
        unsafe {
            c2v = *p;
        }
    }
    c1v = 0;
    ret.c1 = c1v;
    ret.c2 = c2v;
    return ret;
}
fn main() -> i32 {
    var s: S = foo();
    if (s.c1 != 0) {
        abort();
    }
    return 0;
}
