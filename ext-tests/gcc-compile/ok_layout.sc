// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/layout.c
// tags: portable c89
// c-note: the struct tag foo is renamed foo_s because SafeC shares one
// c-note: namespace for the tag and the function foo (E201). foof is
// c-note: declared extern "C"; the implicit-int return becomes void.
struct foo_s { a: c_char }
extern "C" {
    fn foof(p: ptr foo_s) -> void;
}
fn foo() -> void {
    var bar: [3]foo_s = [foo_s { a: 0 as c_char }, ..];
    bar[0].a = '0' as c_char;
    bar[1].a = '1' as c_char;
    bar[2].a = '2' as c_char;
    unsafe {
        foof((&bar[0]) as ptr foo_s);
    }
}
