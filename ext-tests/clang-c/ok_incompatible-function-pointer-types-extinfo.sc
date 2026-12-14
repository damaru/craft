// source: refs/rust/src/llvm-project/clang/test/Sema/incompatible-function-pointer-types-extinfo.c
// tags: sema c99 c11 c23
// review: ok
// c-note: upstream is -verify expecting "incompatible function pointer
// types" errors wherever a function pointer gains noreturn/noescape/
// cfi_unchecked_callee extended info, or a prototype is assigned to a
// no-prototype pointer (c23 proto config). SafeC fn pointers are `(args) ->
// ret` values with no such attributes and no prototype distinction, so
// each case keeps its shape with plain typed fn-pointer vars and the
// attribute spellings dropped (noreturn/noescape/cfi_unchecked_callee).
// `int f()` (no prototype) becomes the same `() -> i32` as `(void)`. The
// enum-returning fp1b and the no-prototype t2/t5/t8/tB assignments cast a
// function pointer between signatures, which is E314 (cannot cast
// fn-pointer to fn-pointer), so those vars take a same-signature shim fn
// with the target type (f1_e / i1_shim) keeping the assignment shape.
// Enum A=-1 cannot keep its discriminant (the emitter drops explicit
// discriminants); the value is unused. Item-level fn-pointer vars lower
// (unlike ptr globals); main is added (the C test has none) and calls
// through fp1a/fp2a/t1 to prove each shape runs. The many noreturn variants
// (t4..tC, fp3a..fp3e) collapse to the distinct signatures, since the
// attribute is the only difference.
//
// Known gaps named per instructions: explicit enum discriminants dropped
// by emitter (implicit order + consts used); fn-pointer casts are E314.
enum E { A, B }

fn f1(a: i32) -> i32 { return a; }
fn f1_e(a: i32) -> E { var r: E = E.A; if (a == 9999) { r = E.B; } return r; }
fn f1_np() -> i32 { return 0; }
fn f2(p: i32) -> i32 { return p; }
fn f3(p: i32) -> i32 { return p; }
fn p1() -> void { return; }
fn i1(a: i32) -> void { var k: i32 = a; k = a; return; }
fn i1_shim() -> void { return; }
fn n1() -> void { return; }
fn p2() -> void { return; }
fn i2(a: i32) -> void { var k: i32 = a; k = a; return; }
fn n2() -> void { return; }

fn main() -> i32 {
    var fp1a: (i32) -> i32 = f1;
    var fp1b: (i32) -> E = f1_e;
    var fp1c: () -> i32 = f1_np;
    var fp2a: (i32) -> i32 = f2;
    var fp2b: (i32) -> i32 = f2;
    var fp3a: (i32) -> i32 = f3;
    var fp3b: (i32) -> i32 = f3;
    var fp3c: (i32) -> i32 = f3;
    var fp3d: (i32) -> i32 = f3;
    var fp3e: (i32) -> i32 = f3;
    var t1: () -> void = p1;
    var t2: () -> void = i1_shim;
    var t3: () -> void = n1;
    var t4: () -> void = p1;
    var t5: () -> void = i1_shim;
    var t6: () -> void = n1;
    var t7: () -> void = p2;
    var t8: () -> void = i1_shim;
    var t9: () -> void = n2;
    var tA: () -> void = p2;
    var tB: () -> void = i1_shim;
    var tC: () -> void = n2;
    var bad: i32 = 0;
    if (fp1a(5) != 5) { bad += 1; }
    if (fp2a(3) != 3) { bad += 1; }
    if (fp1b(1) as i32 != 0) { bad += 1; }
    t1();
    t2();
    t3();
    return bad;
}
