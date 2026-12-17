// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34138.c
// tags: portable c89
// c-note: the two free() calls in freeparam are dropped: the cinclude
// c-note: stdlib free rejects a ptr void argument and a hand extern free
// c-note: is a prelude-name collision. The volatile qualifier and the
// c-note: inline keyword are dropped. &shellparam is taken inside unsafe.
struct shparam { p: ptr ptr c_char, foo: i32 }
var shellparam: shparam = shparam { p: null, foo: 0 };
fn freeparam(param: ptr shparam, ap: ptr ptr c_char) -> void { }
fn dotcmd(p: ptr ptr c_char) -> void {
    var sp: ptr shparam = null;
    unsafe {
        sp = (&shellparam) as ptr shparam;
    }
    freeparam(sp, p);
}
fn evaltree() -> void {
    var evalfn: (ptr ptr c_char) -> void = dotcmd;
}
