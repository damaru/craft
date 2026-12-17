// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050328-1.c
// tags: portable c89 gcc-ext
// c-note: the void prototypes of foo and bar are dropped (their
// c-note: definitions follow); extern inline baz becomes a plain
// c-note: fn. Passing the function baz itself uses its address
// c-note: ((&baz) as ptr void), since a function value cannot be
// c-note: cast to ptr void directly.
extern "C" {
    fn fn1(p: ptr void) -> void;
    fn fn2(p: ptr void) -> void;
}
fn baz() -> ptr void {
    return null;
}
fn foo() -> void {
    fn1(baz());
    fn2(baz());
}
fn bar() -> void {
    fn1(baz());
    fn2((&baz) as ptr void);
}
