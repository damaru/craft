// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/funlike-5.c
// tags: portable needs-cpp
// xfail: field access through a raw pointer is E400 and the required unsafe block is E399
// c-note: dg-do preprocess -traditional-cpp -E -dD; the file declares
// c-note: int __srget(char*) and defines __sgetc(p)
// c-note: (--(p)->_r < 0 ? __srget(p) : (int)(*(p)->_p++)), getc(fp)
// c-note: __sgetc(fp) and getchar() getc(stdin). SafeC has no
// c-note: preprocessor and no traditional mode, so the function-like
// c-note: macros become plain fns, e ? x : y becomes
// c-note: if (e) { x } else { y }, (p)->_r is p._r (field access
// c-note: through a raw pointer, E400 without unsafe, and an explicit
// c-note: unsafe block is E399), *(p)->_p++ is sequenced as the read
// c-note: of _p followed by p._p += 1, (int) stays i32, the unnamed C
// c-note: struct is named S, and stdin (FILE*) is a ptr void place
// c-note: holder. The macros are never used by code in the file.
// c-note: Only main is added (the C file has no main).
struct S {
    _r: i32,
    _p: ptr c_char,
}
extern "C" {
    fn __srget(p: ptr S) -> i32;
}
var stdin: ptr S = null;
fn __sgetc(p: ptr S) -> i32 {
    var v: i32 = 0;
    if (p._r < 0) {
        v = __srget(p);
    } else {
        v = *p._p as i32;
        p._p = p._p + 1;
    }
    return v;
}
fn getc(fp: ptr S) -> i32 {
    return __sgetc(fp);
}
fn getchar() -> i32 {
    return getc(stdin);
}
fn main() -> i32 {
    return 0;
}
