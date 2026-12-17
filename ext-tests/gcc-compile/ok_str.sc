// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/str.c
// tags: portable c89
// c-note: dg option line dropped. K&R bar() is normalized to a
// c-note: no-parameter fn returning i32 (implicit int) with an
// c-note: added return 0. barfoo is declared extern "C" here
// c-note: (called undeclared in C); the foobar array decays
// c-note: via (&foobar[0]) as ptr foo_s. The struct tag foo
// c-note: is renamed foo_s (tag and function share a namespace
// c-note: in SafeC).
struct foo_s {
    a: c_char,
    b: c_char
}
extern "C" {
    fn barfoo(p: ptr foo_s) -> void;
}
fn bar() -> i32 {
    var foobar: [100]foo_s = [foo_s {}, ..];
    foobar[1].a = ('a' as c_char);
    foobar[2].a = ('b' as c_char);
    barfoo((&foobar[0]) as ptr foo_s);
    return 0;
}