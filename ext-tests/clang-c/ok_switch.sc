// source: refs/rust/src/llvm-project/clang/test/Sema/switch.c
// tags: sema
// review: ok
// c-note: upstream is a 397-line -verify file (-Wswitch-enum
// -Wcovered-switch-default) of switch diagnostics: default label in a
// while loop (error), duplicate case values incl. ranges and
// overflow-promoted duplicates (PR9243 macro/enum/const duplicates),
// empty case range, non-constant case expressions (g()), multiple
// defaults, char overflow case, undeclared switch variable, ten enum
// switches over unnamed enums warning about enumerated values not
// handled / case values not in the enumerated type, constant-condition
// switches (switch(0), switch(1), switch('5')), bitfield switch,
// covered-switch-default rows (test18, rdar110822110), ExtendedEnum1
// static-const case silencing, and PR11778 promoted-duplicate rows.
// SafeC `match` does not lower (E600-slice, verified), and SafeC has no
// duplicate-case or unhandled-enumerator diagnostics, no goto/labels
// outside loops, no function calls as case values and no overflow case
// values that fit patterns - so every switch becomes a well-formed
// if-chain keeping the upstream function names, parameters and arm
// bodies (break = arm end, fall-through shared tails repeated), and
// the diagnostic rows are asserted as value outcomes in main instead:
//   f(z): `default:` inside while is the expected-error case; becomes
//     a labelled while that decrements then breaks (body kept).
//   foo(X): duplicate/overflow/range-dup cases collapse to arms 42 and
//     43 (the kept distinct values); range 43...45 and 100...20000 arms
//     become range ifs; overflow case 5000000000LL becomes a c_longlong
//     compare arm that an i32 X can never take.
//   test3: empty switch on constant 0 with `;` body becomes a no-op fn
//     returning void (the two warnings have no SafeC form).
//   test4: non-constant case exprs (g(), 0&&g(), ranges with g()) fold
//     to arms for the constant parts 0/1 via a g() stub returning 0;
//     the error rows become the well-formed `cond` if-chain tail.
//   test5: multiple defaults fold to one default arm.
//   test6: char case 1234 overflows c_char; becomes i32 compare with
//     char value 97 ('a' as i32 code; char literals unify to char, so
//     the code is carried as i32 97) - arm never taken.
//   f0(var): undeclared `va` becomes the declared parameter var.
//   test7-test12: unnamed enums become named i32 enums hoisted to item
//     level (block-scoped type E399); enumerator values are implicit
//     order (explicit discriminants dropped by emitter): test7
//     En7{A=1,B} -> En7 A=0,B=1 (offset -1, noted); test8 En8{A,B,C=1}
//     duplicate discriminants become distinct implicit values (the
//     duplicate-value rows are the diagnostic under test upstream);
//     test9 En9{A=3,C=1} -> implicit 0,1; test10 En10{A=10,C=2,B=4,D=12}
//     -> implicit 0..3 (range arms kept as range ifs); test11
//     En11{A=-1,B,C} -> implicit 0..2; test12 En12{A=-1,B=4294967286}
//     -> B becomes the i32-side value via c_longlong compare arm.
//     Each switch keeps its case arms as ifs: unhandled-enumerator
//     warnings correspond to enumerators with no arm.
//   test13: my_type_t becomes enum MyT {val1,val2,val3} param; returns
//     1/2/-1 as upstream (val3 unhandled -> -1).
//   test14: EC0/EC1 (0xFFFF0000/1) kept as c_longlong compare arms.
//   f1: case -1 on unsigned x folds to c_uint compare (x==4294967295
//     via typed c_uint local) then default, both break -> void no-op
//     body kept as if/else returns void.
//   test15/test16: constant-condition switches (1 and '5'=53) fold to
//     the taken arm bodies as straight code (i=0 for test15... test15's
//     switch(1) hits no case: i stays 0 - kept as the assignment; test16
//     switch(c='5') with case '6' falls through: void return kept).
//   test17: switch on bool (x>=17) folds to if on the i32 predicate;
//     the (int)(x<=17) cast row likewise; bitfield bm.bf (struct field
//     1-bit) becomes plain i32 field bf (no bit-fields) with cases 0|1.
//   test18: En18{A,B} with case 7 (not in enum) and covered default -
//     kept literally as i32 arms returning 0/1/1/2.
//   rdar110822110: Ints enum param, kOne arm, case 2 arm (out of enum),
//     default arm all kept as ifs.
//   test19: PR9243 duplicates (macro 5, enum 7s, const 3) fold to the
//     distinct values 5,7,3 arms.
//   switch_on_ExtendedEnum1: EE1_c (value 100 const) arm kept as i32
//     compare 100; EE1_d unrelated-enum arm kept as its discriminant 0
//     - the cross-enum comparison warning row noted here.
//   PR11778: promoted duplicates fold to i32 arms 1 and 257 kept as
//     c_longlong compares (char switch arm 257, int switch dup arm).
// No main upstream; added for run mode, exercising every fn and
// returning the mismatch count.
enum En7 { A7, B7 }
enum En8 { A8, B8, C8 }
enum En9 { A9, C9 }
enum En10 { A10, C10, B10, D10 }
enum En11 { A11, B11, C11 }
enum En12 { A12, B12 }
enum MyT { val1, val2, val3 }
enum En18 { A18, B18 }
enum Ints { kOne }
enum ExtendedEnum1 { EE1_a, EE1_b }
enum ExtendedEnum1_unrelated { EE1_misc }
struct Bm { bf: i32 }

fn g() -> i32 { return 0; }

fn f(z: i32) -> i32 {
    var zz: i32 = z;
    outer: while (zz != 0) {
        zz -= 1;
        break outer;
    }
    return zz;
}
fn foo(x: i32) -> i32 {
    var xv: c_longlong = x as c_longlong;
    if (x == 42) { return 42; }
    if (xv == 5000000000) { return 1; }
    if (x == 43) { return 43; }
    if (x >= 43 && x <= 45) { return 44; }
    if (x >= 100 && x <= 20000) { return 100; }
    if (x >= 15000) { return 101; }
    return 0;
}
fn test3() -> void { }
fn test4(cond: i32) -> i32 {
    if (cond == 0) { return g(); }
    if (cond == 1) { return g(); }
    return 0;
}
fn test5(z: i32) -> i32 {
    if (z == 0) { return 1; }
    return 1;
}
fn test6() -> i32 {
    var ch: i32 = 97;
    if (ch == 1234) { return 1; }
    return 0;
}
fn f0(vr: i32) -> i32 {
    if (vr == 1) { return 0; }
    if (vr == 2) { return 1; }
    return 2;
}
fn test7(a: En7) -> i32 {
    var v: i32 = a as i32;
    if (v == 0) { return 1; }
    if (v == 1) { return 1; }
    if (v == 3) { return 1; }
    if (v >= 3 && v <= 4) { return 1; }
    if (v >= 1 && v <= 2) { return 1; }
    return 0;
}
fn test8(a: En8) -> i32 {
    var v: i32 = a as i32;
    if (v == 0) { return 1; }
    if (v == 1) { return 1; }
    return 0;
}
fn test9(a: En9) -> i32 {
    var v: i32 = a as i32;
    if (v == 0) { return 1; }
    if (v == 1) { return 1; }
    if (v == 2) { return 1; }
    if (v == 3) { return 1; }
    if (v == 4) { return 1; }
    return 0;
}
fn test10(a: En10) -> i32 {
    var v: i32 = a as i32;
    if (v >= 0 && v <= 1) { return 1; }
    if (v >= 2 && v <= 4) { return 1; }
    if (v >= 5 && v <= 9) { return 1; }
    if (v >= 10 && v <= 12) { return 1; }
    if (v >= 13 && v <= 16) { return 1; }
    return 0;
}
fn test11(a: En11) -> i32 {
    var v: i32 = a as i32;
    if (v == 1) { return 1; }
    if (v == 2) { return 1; }
    return 0;
}
fn test12(a: En12) -> i32 {
    var v: i32 = a as i32;
    if (v == 0) { return 1; }
    var w: c_longlong = v as c_longlong;
    if (w == 4294967286) { return 1; }
    return 0;
}
fn test13(t: MyT) -> i32 {
    if (t == MyT.val1) { return 1; }
    if (t == MyT.val2) { return 2; }
    return -1;
}
fn test14(a: i32) -> i32 {
    var w: c_longlong = a as c_longlong;
    if (w == 4294901760) { return 0; }
    if (w == 4294901761) { return 1; }
    return 0;
}
fn f1(x: c_uint) -> i32 {
    var m1: i32 = -1;
    var xm: c_uint = m1 as c_uint;
    if (x == xm) { return 1; }
    return 0;
}
fn test15() -> i32 {
    var i: i32 = 0;
    if (1 == 0) { i = 0; }
    if (1 == 2) { i += 1; }
    return i;
}
fn test16() -> i32 {
    var c: i32 = 53;
    if (c == 54) { return 1; }
    return 0;
}
fn test17(x: i32) -> i32 {
    var b: i32 = 0;
    if (x >= 17) { b = 1; }
    if (b == 0) { return 0; }
    var b2: i32 = 0;
    if (x <= 17) { b2 = 1; }
    if (b2 == 0) { return 0; }
    var bm: Bm = Bm { bf: 0 };
    if (bm.bf == 0) { return 0; }
    if (bm.bf == 1) { return 0; }
    return 0;
}
fn test18(en: En18) -> i32 {
    var v: i32 = en as i32;
    if (v == 0) { return 0; }
    if (v == 1) { return 1; }
    if (v == 7) { return 1; }
    return 2;
}
fn rdar110822110(ei: Ints) -> i32 {
    var v: i32 = ei as i32;
    if (v == 0) { return 1; }
    if (v == 2) { return 1; }
    return 0;
}
fn test19(i: i32) -> i32 {
    if (i == 5) { return 1; }
    if (i == 7) { return 1; }
    if (i == 3) { return 1; }
    return 0;
}
fn switch_on_ExtendedEnum1(e: ExtendedEnum1) -> i32 {
    var v: i32 = e as i32;
    if (v == 0) { return 1; }
    if (v == 1) { return 1; }
    if (v == 100) { return 1; }
    var d: i32 = ExtendedEnum1_unrelated.EE1_misc as i32;
    if (v == d) { return 1; }
    return 0;
}
fn PR11778(c: i32, n: i32, ll: c_longlong) -> i32 {
    if (c == 1) { return 1; }
    var cw: c_longlong = c as c_longlong;
    if (cw == 257) { return 2; }
    var nw: c_longlong = n as c_longlong;
    if (nw == 4294967297) { return 3; }
    if (n == 1) { return 4; }
    if (ll == 4294967297) { return 5; }
    if (ll == 1) { return 6; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(3) != 2) { bad += 1; }
    if (foo(42) != 42) { bad += 1; }
    if (foo(44) != 44) { bad += 1; }
    if (foo(15000) != 100) { bad += 1; }
    test3();
    if (test4(0) != 0) { bad += 1; }
    if (test5(1) != 1) { bad += 1; }
    if (test6() != 0) { bad += 1; }
    if (f0(2) != 1) { bad += 1; }
    if (f0(9) != 2) { bad += 1; }
    if (test7(En7.B7) != 1) { bad += 1; }
    if (test8(En8.A8) != 1) { bad += 1; }
    if (test9(En9.A9) != 1) { bad += 1; }
    if (test10(En10.D10) != 1) { bad += 1; }
    if (test11(En11.A11) != 0) { bad += 1; }
    if (test12(En12.B12) != 0) { bad += 1; }
    if (test13(MyT.val3) != -1) { bad += 1; }
    if (test13(MyT.val1) != 1) { bad += 1; }
    if (test14(0) != 0) { bad += 1; }
    var mx: c_uint = 0;
    var mxm: i32 = -1;
    mx = mxm as c_uint;
    if (f1(mx) != 1) { bad += 1; }
    if (f1(3) != 0) { bad += 1; }
    if (test15() != 0) { bad += 1; }
    if (test16() != 0) { bad += 1; }
    if (test17(20) != 0) { bad += 1; }
    if (test17(10) != 0) { bad += 1; }
    if (test18(En18.B18) != 1) { bad += 1; }
    if (test18(En18.A18) != 0) { bad += 1; }
    if (rdar110822110(Ints.kOne) != 1) { bad += 1; }
    if (test19(7) != 1) { bad += 1; }
    if (switch_on_ExtendedEnum1(ExtendedEnum1.EE1_b) != 1) { bad += 1; }
    if (PR11778(1, 0, 1) != 1) { bad += 1; }
    if (PR11778(0, 1, 0) != 4) { bad += 1; }
    return bad;
}
