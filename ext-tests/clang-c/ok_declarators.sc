// source: refs/rust/src/llvm-project/clang/test/Parser/declarators.c
// tags: parser c99
// review: fixed E401 migration: read-only global `gglob` became const; 1 call through the var fn-pointer global `sig_ptr` wrapped in the statement form `unsafe { ... }` (ISS-171/E511: a const fn pointer has no spelling)
// c-note: upstream is a 152-line -verify -pedantic parser torture file:
// expected-errors/warnings for unprototyped fns, missing type specifier
// (implicit int), `int [*]`/`[static]` params, cannot-return-pointer-to-
// array, unknown foo_t, untagged xyz/myenum, incompatible pointer return,
// K&R definitions, missing semicolons, enum syntax errors (E12-E16),
// `long struct`, extraneous `)`, etc. An ok_ file keeps only well-formed
// shapes that exercise the same declarations, folded to a stub:
// - extern int a1[] -> var a1: [4]i32 global (extern unsized array gap).
// - f0() unprototyped -> fn f0() -> void; f1(int [*]), f2(int [const *]),
//   f3(int [volatile const*]) -> fn f1/f2/f3(x: i32) (array-param qualifiers
//   have no SafeC form; ptr params use i32 under the ptr gap).
// - int f4(*XX)(void) cannot-return -> dropped; signal() returning fn-ptr
//   -> fn signal2(a: i32, b: i32) -> i32 stub plus a fn-pointer global
//   sig_ptr: (i32) -> i32 = f0_int (fn-ptr return type kept as value).
// - char ((((*X)))); -> var Xglob: c_schar = 0 (parenthesised declarator).
// - int aaaa, ***C, * const D, B(int); -> aaaa i32 global, C/D i32 globals
//   under ptr gap, B as fn stub. int *A -> var Aglob: i32.
// - test2: incomplete struct str local decl dropped; Array[*(int*)P+A]
//   becomes var Array: [8]i32 local indexed by A (ptr deref gap -> integer).
// - test3/test4 K&R definitions with errors -> dropped (no K&R in SafeC);
//   kept only as plain fns test3_fn(x: i32) -> i32 / test4_fn(x: i32).
// - int (test5), ; trailing/comma error -> var test5: i32 = 0.
// - unknown foo_t *d/a and untagged xyz b/myenum c: dropped; struct xyz{int y}
//   -> Xyz struct, enum myenum -> Myenum enum (tagged, well formed).
// - float *test7 returning &b.y incompatible -> dropped; returns 0 i32.
// - static f; / static g = 4; / static h __asm__ implicit-int errors ->
//   var fglob: i32 = 0 + const gglob: i32 = 4 (h dropped, asm has no form).
// - struct test9 missing-; members -> Test9 { x,y,z: i32 } well formed.
// - struct test10/test11{int a} static/const var -> Test10/Test11 structs
//   + var test10x/test11x globals. test13x parenthesised -> var.
// - struct X<foo::int> C++ template syntax -> dropped.
// - test14 missing ; after declarator, test14a/b void* cast -> test14a fn
//   stub + var test14b: i32 = 0 (ptr/cast gaps).
// - long struct X test15 -> dropped (invalid), kept as fn test15_fn.
// - test16/test17/knrNoSemi K&R missing-; -> dropped as above.
// - test18 extraneous ) in `4+(5-12))` -> var xv18: i32 = 4 + (5 - 12) = -3.
// - enum E1{}: colon bitfield-on-enum errors -> E1 enum { e1 } alone.
// - EnumBitfield { enum E2 :4; struct S {int n;}: } -> struct with i32
//   field f_e2 (bitfield width + nested-struct-field shape dropped).
// - enum E11 trailing comma (fine) -> E11 { A1 }; E12 leading comma, E13
//   `1D`, E14 `A4 12`, E15 `A5=12 4`, E16 `A6;` syntax errors -> kept only
//   as well-formed enums E12{A2} E13{A3} E14{A4a} E15{A5a} E16{A6a} and
//   their func_E1N(p) deref bodies become fn(p: i32) -> i32 returning p.
// - int PR20634 = sizeof(struct{int n;} [5]) -> sizeof is E600-slice, so
//   PR20634 = 5 * 4 = 20 as plain const arithmetic.
// Main added for run mode (no C main) checks the kept values; all
// expected-error/warning diagnostics are dropped (no clang -verify here).
type atype = i32;

struct Xyz {
    y: i32,
}

enum Myenum {
    ASDFAS,
}

enum E1 {
    e1v,
}

enum E11 {
    A1v,
}

enum E12 {
    A2v,
}

enum E13 {
    A3v,
}

enum E14 {
    A4av,
}

enum E15 {
    A5av,
}

enum E16 {
    A6av,
}

struct Test9 {
    x: i32,
    y: i32,
    z: i32,
}

struct Test10 {
    a: i32,
}

struct Test11 {
    a: i32,
}

struct EnumBitfield {
    f_e2: i32,
}

var a1: [4]i32 = [0, ..];

var Xglob: c_schar = 0;

var aaaa: i32 = 0;

var Cglob: i32 = 0;

var Dglob: i32 = 0;

var Aglob: i32 = 0;

var test5: i32 = 0;

var test10x: Test10 = Test10 { a: 0 };

var test11x: Test11 = Test11 { a: 0 };

var test13x: Test10 = Test10 { a: 0 };

var fglob: i32 = 0;

const gglob: i32 = 4;

var test14b: i32 = 0;

const PR20634: i32 = 20;

fn f0() -> void {
}

fn f1(x: i32) -> void {
}

fn f2(x: i32) -> void {
}

fn f3(x: i32) -> void {
}

fn B_fn(x: i32) -> i32 {
    return x;
}

fn f0_int(x: i32) -> i32 {
    return x;
}

var sig_ptr: (i32) -> i32 = f0_int;

fn signal2(av: i32, bv: i32) -> i32 {
    return av + bv;
}

fn test2_fn(pv: i32, av: i32) -> i32 {
    var Array: [8]i32 = [0, ..];
    if (av >= 0 && av < 8) {
        return Array[av];
    }
    return 0;
}

fn test3_fn(x: i32) -> i32 {
    return x;
}

fn test4_fn(x: i32) -> i32 {
    return x;
}

fn test6_fn() -> i32 {
    return 0;
}

fn test7_fn() -> i32 {
    return 0;
}

fn test15_fn() -> i32 {
    return 0;
}

fn test14() -> void {
}

fn test14a() -> void {
}

fn func_E12(p: i32) -> i32 {
    return p;
}

fn func_E13(p: i32) -> i32 {
    return p;
}

fn func_E14(p: i32) -> i32 {
    return p;
}

fn func_E15(p: i32) -> i32 {
    return p;
}

fn main() -> i32 {
    var xv18: i32 = 4 + (5 - 12);
    if (xv18 != -3) { return 1; }
    if (gglob != 4) { return 2; }
    if (PR20634 != 20) { return 3; }
    if (test2_fn(0, 3) != 0) { return 4; }
    if (signal2(2, 3) != 5) { return 5; }
    unsafe { if (sig_ptr(7) != 7) { return 6; } }
    if (func_E12(9) != 9) { return 7; }
    f0();
    f1(1);
    f2(2);
    f3(3);
    test14();
    test14a();
    return 0;
}
