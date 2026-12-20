// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/libbuiltins-ctype-powerpc64.c
// tags: sema powerpc64
// review: ok
// c-note: upstream is a CodeGen/FileCheck test (emit-llvm) asserting that all
// 14 ctype builtins (isalnum isalpha isblank iscntrl isdigit isgraph islower
// isprint ispunct isspace isupper isxdigit tolower toupper) are called with a
// signext i32 and declared signext. SafeC has no IR output, so the shape is
// kept as calls. The c99 prelude cinclude("ctype.h") would emit the real
// #include <ctype.h>, whose glibc macros (isalnum etc. as array-subscript
// macros) break the emitted declarations ("expected expression before ')'");
// declaring all 14 with extern "C" and the same c_int signatures avoids that
// include, so no cinclude is used. A literal cast to c_int from an untyped
// literal is E314, so the argument is built by wid(), a helper returning a
// typed local (the known typed-local/helper workaround); c_int results are
// narrowed to i32 to avoid mixed-int arithmetic E300. Only a representative
// sum is checked (the test only asserts the call/declaration shape).
// main is added (the C test has none).
extern "C" {
    fn isalnum(c: c_int) -> c_int;
    fn isalpha(c: c_int) -> c_int;
    fn isblank(c: c_int) -> c_int;
    fn iscntrl(c: c_int) -> c_int;
    fn isdigit(c: c_int) -> c_int;
    fn isgraph(c: c_int) -> c_int;
    fn islower(c: c_int) -> c_int;
    fn isprint(c: c_int) -> c_int;
    fn ispunct(c: c_int) -> c_int;
    fn isspace(c: c_int) -> c_int;
    fn isupper(c: c_int) -> c_int;
    fn isxdigit(c: c_int) -> c_int;
    fn tolower(c: c_int) -> c_int;
    fn toupper(c: c_int) -> c_int;
}
fn wid(v: i32) -> c_int { var w: c_int = v as c_int; return w; }
fn nar(v: c_int) -> i32 { return v as i32; }
fn tst(x: c_int) -> i32 { unsafe {
    var r: i32 = 0;
    var v0: c_int = isalnum(x);
    var v1: c_int = isalpha(x);
    var v2: c_int = isblank(x);
    var v3: c_int = iscntrl(x);
    var v4: c_int = isdigit(x);
    var v5: c_int = isgraph(x);
    var v6: c_int = islower(x);
    var v7: c_int = isprint(x);
    var v8: c_int = ispunct(x);
    var v9: c_int = isspace(x);
    var v10: c_int = isupper(x);
    var v11: c_int = isxdigit(x);
    var v12: c_int = tolower(x);
    var v13: c_int = toupper(x);
    r += nar(v0);
    r += nar(v1);
    r += nar(v2);
    r += nar(v3);
    r += nar(v4);
    r += nar(v5);
    r += nar(v6);
    r += nar(v7);
    r += nar(v8);
    r += nar(v9);
    r += nar(v10);
    r += nar(v11);
    r += nar(v12);
    r += nar(v13);
    return r;
} }
fn main() -> i32 { return tst(wid(65)) - 54698; }
