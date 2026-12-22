// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38564.c
// tags: portable c89
// c-note: the self-referential struct initializer {&p,&p} is
// c-note: sequenced through a pointer temp inside unsafe. s is a
// c-note: var global cast to ptr void inside unsafe. The ternary
// c-note: in dialog_calendar is sequenced as an if.
struct S {
    n: ptr S,
    p: ptr S,
}
var s: ptr S = null;
extern "C" {
    fn bar(p: ptr void) -> void;
}
fn foo(x: i32) -> i32 {
    var p: S = S {};
    unsafe {
        var pp: ptr S = (&p) as ptr S;
        p.n = pp;
        p.p = pp;
    }
    var i: i32 = 0;
    while (i < x) {
        var sv: ptr void = null;
        unsafe { sv = s as ptr void; }
        bar(sv);
        i += 1;
    }
    var eq: bool = false;
    unsafe {
        var pp2: ptr S = (&p) as ptr S;
        eq = p.n == pp2;
    }
    if (eq) {
        return 1;
    }
    return 0;
}
fn dialog_calendar(state: i32) -> i32 {
    var obj: ptr i32 = null;
    if (state == 1) {
        obj = (&state) as ptr i32;
    }
    var sp: ptr i32 = (&state) as ptr i32;
    if (obj == sp) {
        return 1;
    }
    return 0;
}
