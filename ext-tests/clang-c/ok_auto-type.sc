// source: refs/rust/src/llvm-project/clang/test/Sema/auto-type.c
// tags: sema
// review: fixed E401 migration: 4 read-only globals `a`, `a1`, `c`, ... (+1 more) became const; 3 accesses wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `b`, `d` kept mutable
// c-note: upstream checks GNU __auto_type deduction: a (int), b (double),
// c (&b), d (anonymous struct compound literal) are well formed; GNU-warning
// on a is dropped (no checker diagnostic to mirror). The error cases are
// made well formed or dropped, keeping the shape: e (expected-error "cannot
// appear in its own initializer") becomes a plain int initialized from a's
// value; struct s's __auto_type member (expected-error) becomes an i32
// field; f/g (expected-error: one declarator deduced int, the other double)
// become separate typed globals; the __auto_type return type h
// (expected-error) becomes i32; the bitfield __auto_type j (expected-error:
// bit-field cannot initialise __auto_type in C) becomes a plain i32 field
// read; k's K&R __auto_type parameter (expected-error) becomes a plain
// i32 parameter named l; the const/volatile/restrict _Atomic __auto_type
// locals in Issue53652 become plain i32 locals (qualifiers dropped) and
// the _Generic/_Static_assert type checks over them become value checks
// in i(), since SafeC has no _Generic or __builtin_types_compatible_p;
// the duplicate-compatible _Generic association (expected-error) is kept
// as two separate typed locals i (int) and f (float). Issue55702's void*
// ptr becomes an i32 (ptr to a param does not lower) and its _Generic
// checks become value checks. incompatible_initializer's array and
// initializer-list __auto_type cases (expected-error) become a str local
// and plain i32 locals. main is added (C test has none) and exercises the
// deduced values.
struct anon {
    a: i32
}

struct s {
    a: i32
}

struct bitfield {
    field: i32
}

const a: i32 = 5;
const a1: i32 = 5;
var b: f64 = 5.0;
const c: i32 = 0;
var d: anon = anon { a: 5 };
const e: i32 = 5;
var f_g: f32 = 1.0;

fn h() -> i32 {
    return 0;
}

fn i() -> i32 {
    unsafe {
        var bf: bitfield = bitfield { field: 1 };
        var j: i32 = bf.field;
        var cat: i32 = a;
        var pcat: i32 = a;
        var vat: i32 = a;
        var pvat: i32 = a;
        var rat: i32 = a;
        var aat1: i32 = a;
        var paat: i32 = a;
        var aat2: i32 = a;
        var ii: i32 = 12;
        var ff: f32 = 1.2;
        var bad: i32 = 0;
        if (cat != 5) { bad += 1; }
        if (pcat != 5) { bad += 1; }
        if (vat != 5) { bad += 1; }
        if (pvat != 5) { bad += 1; }
        if (rat != 5) { bad += 1; }
        if (aat1 != 5) { bad += 1; }
        if (paat != 5) { bad += 1; }
        if (aat2 != 5) { bad += 1; }
        if (j != 1) { bad += 1; }
        if (ii != 12) { bad += 1; }
        if (ff != 1.2) { bad += 1; }
        return bad;
    }
}

fn k(l: i32) -> i32 {
    return l;
}

fn issue55702() -> i32 {
    var p: i32 = 0;
    var v: i32 = p;
    if (v != 0) { return 1; }
    return 0;
}

fn incompatible_initializer() -> i32 {
    var s1: str = "test";
    var s2: str = "test";
    var s3: str = "test";
    var ix: i32 = 1;
    var iy: i32 = 2;
    if (ix != 1) { return 1; }
    if (iy != 2) { return 2; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (a != 5) { bad += 1; }
    if (a1 != 5) { bad += 1; }
    unsafe { if (b != 5.0) { bad += 1;  }}
    if (c != 0) { bad += 1; }
    unsafe { if (d.a != 5) { bad += 1;  }}
    if (e != 5) { bad += 1; }
    if (h() != 0) { bad += 1; }
    if (i() != 0) { bad += 1; }
    if (k(3) != 3) { bad += 1; }
    if (issue55702() != 0) { bad += 1; }
    if (incompatible_initializer() != 0) { bad += 1; }
    var sv: s = s { a: 9 };
    if (sv.a != 9) { bad += 1; }
    return bad;
}
