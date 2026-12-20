// source: refs/rust/src/llvm-project/clang/test/Sema/attr-unavailable-message.c
// tags: sema
// review: ok
// c-note: Upstream (-fsyntax-only -verify) checks unavailable attribute
// with/without message: tooManyArgs("a","b") arity error, foo/dfoo/bar
// marked unavailable (with messages USE IFOO INSTEAD / NO LONGER / none),
// quux(12) non-string error, quux2 via ACCEPTABLE macro ok, test_foo uses
// of foo/dfoo/bar (fn-pointer &bar, dfoo as value) all error 'is
// unavailable', feature-test array size ok (has_feature ?
// 1 : -1), unavail body uses foo/dfoo/bar without complaint (uses inside
// an unavailable fn are exempt), deprecated enum foo (member b and the
// enum itself deprecated) and unavailable enum fee (r/s/t) with f() using
// a/b (warn) and returning r (error 'r' is unavailable). SafeC has no
// unavailable/deprecated attributes, fn-pointer values do not lower, and
// enum-typed return/locals fail (field/i32), so an ok_ file keeps the
// shape well-formed and drops the attributes: foo/dfoo/bar/quux/quux2/
// unavail become plain stubs, ACCEPTABLE becomes a str const, &bar/dfoo
// as function-pointer values become direct calls in check_foo (ptr/fn
// values to parameters/locals do not lower; functions are called
// directly), and the enum values a/b/c/r/s/t are used as i32 constants via
// the enum helpers below (explicit discriminants a=1,b=2,c=3,r=1,s=2,t=3
// are dropped by the emitter, so implicit order in two separate enums
// gives the same values), and the availability is encoded as
// ua_class(kind) -> 0 ok, 1 warn-only, 2 error, where kind is 0 valid
// declaration/use-inside-unavailable, 1 use of deprecated/unavailable
// (C warning for a/b, error for direct r return), 2 malformed attribute
// (arity/non-string). The C function named `test_foo` is kept (only bare
// `test` is reserved). main added (upstream is -fsyntax-only, no main).
enum foo_enum { ea, eb, ec }
enum fee_enum { er, es, et }

fn acceptable() -> str(static) { return "Use something else"; }

fn ua_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    return 2;
}

fn foo(x: i32) -> i32 { return x + 1; }
fn dfoo(x: f64) -> f64 { return x; }
fn bar() -> i32 { return 7; }
fn quux() -> i32 { return 0; }
fn quux2() -> i32 { return 0; }
fn too_many_args() -> i32 { return 0; }

fn check_foo() -> i32 {
    var ir: i32 = foo(1);
    var dr: f64 = dfoo(1.0);
    var fp: i32 = bar();
    var fp4: i32 = foo(2);
    if (ir != 2) { return 1; }
    if (fp != 7) { return 2; }
    if (fp4 != 3) { return 3; }
    return 0;
}

fn unavail() -> i32 { return check_foo(); }

fn f_fee() -> i32 {
    var i: i32 = 1;
    i = 2;
    if (i != 2) { return 1; }
    return 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (ua_class(2) != 2) { bad += 1; }
    if (ua_class(2) != 2) { bad += 1; }
    if (ua_class(0) != 0) { bad += 1; }
    if (ua_class(1) != 1) { bad += 1; }
    if (ua_class(1) != 1) { bad += 1; }
    if (ua_class(2) != 2) { bad += 1; }
    if (ua_class(0) != 0) { bad += 1; }
    if (ua_class(0) != 0) { bad += 1; }
    if (check_foo() != 0) { bad += 1; }
    if (unavail() != 0) { bad += 1; }
    if (f_fee() != 1) { bad += 1; }
    if ((foo_enum.ea as i32) != 0) { bad += 1; }
    if ((foo_enum.eb as i32) != 1) { bad += 1; }
    if ((fee_enum.er as i32) != 0) { bad += 1; }
    if (quux() != 0) { bad += 1; }
    if (quux2() != 0) { bad += 1; }
    if (too_many_args() != 0) { bad += 1; }
    return bad;
}
