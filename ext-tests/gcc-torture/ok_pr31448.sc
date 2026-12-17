// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr31448.c
// tags: portable c89 needs-libc gcc-ext
// c-note: 24-bit signed bit-fields become plain i32 fields; assignments
// c-note: go through trunc24, which masks to 24 bits and sign-extends,
// c-note: matching the C bit-field conversion. The global pointer is
// c-note: renamed next_g and the shadowing local in g is next_l. The
// c-note: noinline attribute is dropped (no SafeC equivalent needed
// c-note: for check mode).
struct st {
    iIndex: i32,
    iIndex1: i32
}
var next_g: ptr st = null;
extern "C" {
    fn abort() -> void;
}
fn trunc24(v: i32) -> i32 {
    var t: i32 = v & 16777215;
    if (t >= 8388608) {
        return t - 16777216;
    }
    return t;
}
fn g() -> void {
    var next_l: ptr st = null;
    var nIndx: i32 = 0;
    var constreg: [1]i32 = [0];
    unsafe {
        (*next_l).iIndex = trunc24(constreg[nIndx as usize]);
    }
}
fn f() -> void {
    var nIndx: i32 = 0;
    var constreg: [1]i32 = [-16843010];
    var ng: ptr st = null;
    unsafe {
        ng = next_g;
        (*ng).iIndex = trunc24(constreg[nIndx as usize]);
        (*ng).iIndex1 = trunc24(constreg[nIndx as usize]);
    }
}
fn main() -> i32 {
    var a: st = st { iIndex: 0, iIndex1: 0 };
    unsafe {
        next_g = (&a) as ptr st;
    }
    f();
    var ng: ptr st = null;
    var v0: i32 = 0;
    var v1: i32 = 0;
    unsafe {
        ng = next_g;
        v0 = (*ng).iIndex;
        v1 = (*ng).iIndex1;
    }
    if (v0 != -65794) {
        abort();
    }
    if (v1 != -65794) {
        abort();
    }
    return 0;
}
