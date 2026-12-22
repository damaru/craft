// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr18712.c
// tags: portable c89
// c-note: The foo/foo1 prototypes become extern "C" fns; C return 0
// c-note: (a null void *) becomes null after the infinite loop.
extern "C" {
    fn foo() -> void;
    fn foo1(p: ptr i32) -> void;
}
fn eintr_source(arg: ptr void) -> ptr void {
    var ts: i32 = 0;
    if (arg != null) {
        foo();
    }
    while (true) {
        if (arg != null) {
            foo();
        }
        foo1((&ts) as ptr i32);
    }
    return null;
}
