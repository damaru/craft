// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050516-1.c
// tags: portable c89
// c-note: the file-scope const initializer casts an integer to a
// c-note: pointer, which cannot appear in a const initializer; p
// c-note: is a var global set inside foo under unsafe instead,
// c-note: formed as the address of T.t reached through the
// c-note: 0x4000 pointer.
struct S { s: c_char }
struct T { t: S }
var p: ptr S = null;
fn foo() -> void {
    unsafe {
        var tp: ptr T = (16384 as usize) as ptr T;
        var sp: ptr S = (&(*tp).t) as ptr S;
        p = sp;
        (*p).s = 0;
    }
}
