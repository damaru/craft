// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46388.c
// tags: portable c89
// c-note: struct S is incomplete in C (only pointed to); it is given
// c-note: an empty definition here. The extern objects s/u are
// c-note: defined as var globals (no extern data declarations) and
// c-note: named s_glob/u_glob. The (struct T*)&u cast is inside
// c-note: unsafe.
struct S {
}
struct T {
    t: ptr S
}
var s_glob: S = S { };
var u_glob: S = S { };
fn foo() -> void {
    var tp: ptr T = null;
    var sp: ptr S = null;
    unsafe {
        tp = (&u_glob) as ptr T;
        sp = (&s_glob) as ptr S;
        (*tp).t = sp;
    }
}
