// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110334.c
// tags: portable c89 gcc-ext
// c-note: test is a reserved word in SafeC and is renamed
// c-note: test_fn. The always_inline/inline attributes are
// c-note: dropped. The get_me prototype is omitted and get_me is
// c-note: defined after test_fn (calling a later-defined fn
// c-note: passes check, TI-16). (get_me())() becomes a call
// c-note: through a local fnptr value.
type fnptr = () -> void;
var n: i32 = 0;
fn test_fn() -> void {
    var nv: i32 = 0;
    unsafe {
        nv = n;
    }
    if (nv < 10) {
        var fp: fnptr = get_me();
        fp();
    }
    unsafe {
        n = n + 1;
    }
    return;
}
fn get_me() -> fnptr {
    return test_fn;
}
fn foo() -> void {
    test_fn();
}
