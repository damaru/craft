// source: refs/tinycc/tests/tests2/81_types.c
// tags: portable c89
// c-note: declarator spellings normalised to the fptr aliases; the
// c-note: pointer-to-incomplete enum/struct declarations at file
// c-note: scope are dropped (no complete type exists in SafeC for
// c-note: them and they are unused). int (*fp)(i) calls become fp(i).
// c-note: int (*)() (unspecified parameters) concretises to
// c-note: (i32) -> i32, the form every call in the test uses.

type fptr1 = (i32) -> i32;
type fptr2 = (i32) -> i32;
type fptr3 = (i32) -> i32;
type fptr4 = [4]((i32) -> i32);
type fptr5 = (fptr1) -> i32;
type intx4 = [4]i32;
fn f1(fp: fptr1, i: i32) -> i32 {
    return fp(i);
}
fn f2(fp: fptr2, i: i32) -> i32 {
    return fp(i);
}
fn f3(fp: fptr3, i: i32) -> i32 {
    return fp(i);
}
fn f4(fp: fptr4, i: i32) -> i32 {
    return fp[i](i);
}
fn f5(fp: fptr5, i: fptr1) -> i32 {
    return fp(i);
}
fn f8(y: intx4, i: i32) -> i32 {
    return y[i];
}
fn f9(f: (i32) -> i32, i: i32) -> i32 {
    return f(i);
}
fn main() -> i32 {
    return 0;
}
