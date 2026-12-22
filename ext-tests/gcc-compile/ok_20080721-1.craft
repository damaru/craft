// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080721-1.c
// tags: portable c89 gcc-ext
// c-note: foo/bar are declared extern "C". Casting a function value
// c-note: to ptr void is spelled taking its address first,
// c-note: (&foo) as ptr void, inside unsafe; the ptr void to
// c-note: ptr ptr void cast and the *q dereference are inside unsafe.
// c-note: The function named test is renamed test_fn (test is
// c-note: reserved).
extern "C" {
    fn foo() -> void;
    fn bar() -> void;
}
fn test_fn(b: i32) -> i32 {
    var p: ptr void = null;
    var q: ptr ptr void = null;
    var isnull: bool = false;
    unsafe {
        if (b != 0) {
            p = (&foo) as ptr void;
        } else {
            p = (&bar) as ptr void;
        }
        q = p as ptr ptr void;
        isnull = (*q == null);
    }
    if (isnull) {
        return 1;
    }
    return 0;
}
