// source: refs/rust/src/llvm-project/clang/test/Sema/attr-cfi-salt.c
// tags: sema c11
// review: ok
// c-note: upstream is -verify (c11 and c89/KNR configurations) with expected
// errors/warnings on the cfi_salt attribute: wrong arity, non-string and
// multiple arguments, applying it to variables/plain typedefs, conflicting
// redeclarations, and salt-mismatched function-pointer initialisations.
// SafeC has no cfi_salt attribute, so the macro and every attribute are
// dropped and each declaration is kept well formed: the error cases become
// plain functions/variables, the conflicting pairs collapse to one definition
// each (baz_fn, mux_fn, func1, func2, fp3/fp4 without the noattr errors),
// duplicates foo/bar_t keep both declarations as one fn / one type alias,
// and the KNR-only block is dropped (SafeC requires typed parameters). main
// is added for run mode; the C test has none.
fn bad1() -> i32 { return 0; }
fn bad2() -> i32 { return 0; }
fn bad3() -> i32 { return 0; }
fn foo(a: i32, b: i32) -> i32 { return a * b; }
type bar_t = () -> i32;
var baz: i32 = 0;
fn baz_fn(a: i32, b: i32) -> i32 { return a * b; }
fn mux_fn(a: i32, b: i32) -> i32 { return a * b; }
type qux_t = i32;
type quux_t = () -> i32;
fn func1(a: i32) -> void { }
type vp_i32 = (i32) -> void;
fn func2(a: i32) -> void { }
fn func3(a: i32) -> void { }
fn func4(a: i32) -> void { }
fn main() -> i32 {
    var fp1: vp_i32 = func1;
    var fp2: vp_i32 = func2;
    var fp3: vp_i32 = func3;
    var fp4: vp_i32 = func4;
    fp1(0);
    fp2(0);
    fp3(0);
    fp4(0);
    return foo(2, 3) * 0;
}
