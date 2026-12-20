// source: refs/c-testsuite/tests/single-exec/00209.c
// tags: portable c89
// review: ok
// c-note: the incomplete enum E and struct S get one member each because
// a SafeC pointer needs a complete type; e1/e2 and s1/s2 are the same
// pointer-to-const type as in C; the old-style forward declarations
// int f1(int (), int); etc. are dropped because SafeC declares a function
// once at its definition and the int ()-style parameter spellings map to
// the fptr typedefs; fptr1's unspecified () parameter list becomes (i32)
// because f1 calls it with i; fptr4 is an array of four function pointers
// and f4's parameter decays to a pointer to the first element, so fp[i]
// is *(fp + i); f5's parameter decays the same way and fp(i) is (*fp)(i);
// f8's old-style int ([4]) parameter is written [4]i32 and gets a body
// since SafeC has no forward declarations
enum E { E0 }
struct S { S0: i32 }
type fptr1 = ptr ((i32) -> i32);
type fptr2 = ptr ((i32) -> i32);
type fptr3 = ptr ((i32) -> i32);
type fptr4 = [4](i32) -> i32;
type fptr5 = ptr ((fptr1) -> i32);
var e: ptr E = null;
var e1: ptr const E = null;
var e2: ptr const E = null;
var s: ptr S = null;
var s1: ptr const S = null;
var s2: ptr const S = null;
fn f1(fp: fptr1, i: i32) -> i32 { unsafe {
    return (*fp)(i);
} }
fn f2(fp: fptr2, i: i32) -> i32 { unsafe {
    return (*fp)(i);
} }
fn f3(fp: fptr3, i: i32) -> i32 { unsafe {
    return (*fp)(i);
} }
fn f4(fp: fptr4, i: i32) -> i32 {
    return fp[i as usize](i);
}
fn f5(fp: fptr5, i: fptr1) -> i32 { unsafe {
    return (*fp)(i);
} }
fn f8(fp: [4]i32, i: i32) -> i32 {
    return 0;
}
fn main() -> i32 {
    return 0;
}