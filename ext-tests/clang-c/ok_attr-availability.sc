// source: refs/rust/src/llvm-project/clang/test/Parser/attr-availability.c
// tags: parser
// review: ok
// c-note: upstream is -verify: f3 (redundant introduced) and f5
// (redundant unavailable) are errors, f6 (unavailable overriding other
// changes) and f7-f12 (L/u8/u encoding prefixes on the unevaluated message
// literal) are warnings, f13 (environment= parameter, not permitted in
// C/C++) is an error, and enum E's three enumerators carry malformed
// message= forms (non-string argument, bare message, a second deprecated=
// inside the message string that consumes the closing paren). SafeC has
// no availability attribute, so f0-f13 are plain fns and the malformed
// enumerators become well-formed members (gorf/garf are bare, foo keeps
// its intended message string). main is added for run mode; the C test
// has none.
struct S { x: i32 }
fn f0() -> void { }
fn f1() -> void { }
fn f2() -> void { }
fn f3() -> void { }
fn f4() -> void { }
fn f5() -> void { }
fn f6() -> void { }
fn f7() -> void { }
fn f8() -> void { }
fn f9() -> void { }
fn f10() -> void { }
fn f11() -> void { }
fn f12() -> void { }
fn f13() -> void { }

enum E {
    gorf,
    garf,
    foo
}

fn use_e() -> i32 {
    if ((E.gorf as i32) == (E.garf as i32)) {
        return 1;
    }
    if ((E.garf as i32) == (E.foo as i32)) {
        return 2;
    }
    return 0;
}

fn main() -> i32 {
    return use_e();
}
