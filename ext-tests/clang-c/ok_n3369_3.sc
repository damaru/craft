// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3369_3.c
// tags: conformance c2y
// review: ok
// c-note: upstream is -emit-llvm FileCheck for VLA _Countof: test1
// _Countof(array[n])==n, test2 _Countof(int[n])==n, test3
// array[n][7]: _Countof==n, _Countof(*array)==7, test4 void:
// _Countof(int[7][n++])==7 with n unevaluated, _Countof(int[n++][7])
// ==n with old n then increment, test5: array[1][j+2][j+3][j+4]
// (j=2) counts 1,4,5,6 for arr,*arr,**arr,***arr (single rank, not
// product). SafeC has no _Countof, no VLA (E300/E511) and nested
// arrays do not lower (E600-slice flattened), so each count is the
// plain i32/usize the C code computes; test4 keeps the n++ shapes as
// explicit sequencing on a local copy (assigning to a param is E003,
// return instead). main is added (C has none) and checks all.
fn test1(n: i32) -> i32 {
    var c: i32 = n;
    return c;
}
fn test2(n: i32) -> i32 {
    var c: i32 = n;
    return c;
}
fn test3(n: i32) -> i32 {
    var x: i32 = n;
    var y: i32 = 7;
    return x + y;
}
fn test4(n: i32) -> i32 {
    var m: i32 = n;
    var x: i32 = 7;
    var y: i32 = m;
    m += 1;
    if (x != 7) { return 1; }
    return y;
}
fn test5() -> i32 {
    var bad: i32 = 0;
    var j: i32 = 2;
    var a: i32 = 1;
    var b: i32 = j + 2;
    var c: i32 = j + 3;
    var d: i32 = j + 4;
    if (a != 1) { bad += 1; }
    if (b != 4) { bad += 1; }
    if (c != 5) { bad += 1; }
    if (d != 6) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(5) != 5) { bad += 1; }
    if (test2(9) != 9) { bad += 1; }
    if (test3(3) != 10) { bad += 1; }
    if (test4(4) != 4) { bad += 1; }
    bad += test5();
    return bad;
}
