// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3410.c
// tags: conformance c2y
// review: fixed a3410..e3410 made const (ISS-173)
// c-note: upstream is -verify for N3410 (same identifier with both
// internal and external linkage is ill-formed): func1 has
// `extern int a;` then file-scope `static int a;` is the expected
// error; func2 `extern int b;` after static b is OK; func3 has
// static c,d, a local c hiding them, and `extern int c/d;` inside a
// for scope (FIXME should be diagnosed), plus `for (static int e;;)
// { extern int e; }` OK. SafeC has no linkage specifiers and no
// block-scope extern/static, so a,b,c,d,e become plain distinct
// globals, the local c shadows safely as its own local, and the
// functions keep their shapes calling the globals. The expected
// error site (static a after extern a) is made well formed: a is a
// single global var. main is added (C has none) and exercises all.
const a3410: i32 = 1;
const b3410: i32 = 2;
const c3410: i32 = 3;
const d3410: i32 = 4;
const e3410: i32 = 5;
fn func1() -> i32 {
    return a3410;
}
fn func2() -> i32 {
    return b3410;
}
fn func3() -> i32 {
    var c: i32 = 30;
    var t: i32 = c3410 + d3410 + e3410;
    if (c != 30) { t += 1; }
    var i: i32 = 0;
    while (i < 1) {
        t += c3410;
        i += 1;
    }
    return t;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (func1() != 1) { bad += 1; }
    if (func2() != 2) { bad += 1; }
    if (func3() != 15) { bad += 1; }
    if (a3410 != 1) { bad += 1; }
    if (b3410 != 2) { bad += 1; }
    if (c3410 != 3) { bad += 1; }
    if (d3410 != 4) { bad += 1; }
    if (e3410 != 5) { bad += 1; }
    return bad;
}
