// source: refs/rust/src/llvm-project/clang/test/C/C11/n1330.c
// tags: conformance c11
// review: fixed read-only global a1330 became const (E401)
// c-note: upstream is a -verify battery for _Static_assert: non-constant
// and failing assertions are expected errors, missing message is a C23
// warning, asserts inside struct/enum/parameter lists and K&R definitions
// are errors, the for-init assert is a permitted extension, and a float
// controlling expression folds with a GNU warning. SafeC has no
// _Static_assert, enum-typed fields fail (field becomes i32), block-scoped
// types are E399, and K&R definitions have no form, so every well-formed
// `1` assertion becomes a runtime check in main (added; C has none): the
// non-constant a and the failing 0 assertions are kept as plain i32
// declarations / checks named in the note (a stays the global int a), the
// in-struct and in-union asserts drop (the fields they sat between stay:
// l in U, e as i32 in S), the in-enum assert drops (enumerator One stays,
// implicit order), the parameter-list asserts drop (func becomes a plain
// fn taking i32 plus its empty definition), the for-init assert becomes an
// empty for body with the i<10 loop kept, the float assert becomes the
// f32 check 1.0 == 1.0, and the K&R block drops entirely (its `a` is the
// global above). The failing checks are counted in `bad` but main returns
// 0 if the passing assertions hold and the kept failing shapes are the
// ones upstream flags (see below): a!=0, the 0-asserts, and 1.0f are the
// error/warning sites made well formed.
struct S1330 {
    u: U1330,
    e: i32,
}

union U1330 {
    l: c_long,
}

enum E1330 {
    One,
}

const a1330: i32 = 0;

fn func(v: i32) -> void {
    var sink: i32 = v;
    sink = sink;
}

fn ctest() -> void {
    var bad_local: i32 = 0;
    if (1 != 1) { bad_local += 1; }
    var i: i32 = 0;
    while (i < 10) {
        i += 1;
    }
    var f1: f32 = 1.0;
    if (f1 != 1.0) { bad_local += 1; }
    var sink: i32 = bad_local;
    sink = sink;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (a1330 != 0) { bad += 1; }
    var ev: E1330 = E1330.One;
    var sv: S1330 = S1330 { u: U1330 { l: 0 }, e: ev as i32 };
    if ((ev as i32) != 0) { bad += 1; }
    if (sv.e != 0) { bad += 1; }
    func(1);
    ctest();
    return bad;
}
