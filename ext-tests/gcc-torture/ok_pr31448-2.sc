// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr31448-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 24-bit fields become plain i32 fields; assignments go
// c-note: through trunc24, which masks to 24 bits and sign-extends
// c-note: (0xFEFEFEFE truncates to the i32 value -65794 that main
// c-note: compares against, written 0xFFFEFEFE in C). The global
// c-note: next is renamed nextg and g's shadowing local next becomes
// c-note: nextloc. __builtin_abort becomes abort. Constant tables
// c-note: are function locals as in C. Field stores through the
// c-note: pointer are in unsafe blocks.
extern "C" {
    fn abort() -> void;
}
struct st { iIndex: i32, iIndex1: i32 }
var nextg: ptr st = null;
fn trunc24(var v: i32) -> i32 {
    v = v & 16777215;
    if ((v & 8388608) != 0) {
        v = v - 16777216;
    }
    return v;
}
fn g() -> void {
    var nextloc: ptr st = null;
    var nIndx: i32 = 0;
    var constreg: [1]i32 = [0, ..];
    unsafe {
        (*nextloc).iIndex = trunc24(constreg[nIndx as usize]);
    }
}
fn f() -> void {
    var nIndx: i32 = 0;
    var constreg: [1]i32 = [-16843010, ..];
    var np: ptr st = null;
    unsafe {
        np = nextg;
        (*np).iIndex = trunc24(constreg[nIndx as usize]);
        (*np).iIndex1 = trunc24(constreg[nIndx as usize]);
    }
}
fn main() -> i32 {
    var a: st = st { iIndex: 0, iIndex1: 0 };
    unsafe {
        nextg = (&a) as ptr st;
        f();
        if ((*nextg).iIndex != -65794) {
            abort();
        }
        if ((*nextg).iIndex1 != -65794) {
            abort();
        }
    }
    return 0;
}
