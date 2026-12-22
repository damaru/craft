// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/move_qhi.c
// tags: portable c89
// c-note: K&R definition normalised; a and b are var parameters
// c-note: because the body assigns them. The implicit calls to
// c-note: gurka, foo, bar and gra are given extern "C" shapes
// c-note: matching their call sites. There is no return statement,
// c-note: so move returns void.
extern "C" {
    fn gurka(s: c_char) -> void;
    fn foo(b: c_char, a: c_char) -> void;
    fn bar() -> c_char;
    fn gra(s: c_char) -> void;
}
fn move(var a: c_char, var b: c_char) -> void {
    var s: c_char = a;
    if (s != (0 as c_char)) {
        gurka(s);
    }
    foo(b, a);
    a = bar();
    b = bar();
    gra(s);
}
