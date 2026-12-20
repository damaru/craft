// source: refs/rust/src/llvm-project/clang/test/Parser/generic-selection-type-extension.c
// tags: parser c2x
// review: ok
// c-note: upstream is -verify parsing for the _Generic type-operand
// extension: plain type (int), tag types (struct S/enum E/union U defined
// block-locally), array int[12], pointer-to-array int(*)[12], parenthesised
// type (error, dropped), complex fn-ptr typeof type (dropped in C mode),
// and a struct defined inside the controlling operand; the C++ half
// (#ifdef __cplusplus templates/static_assert) is dropped as no SafeC form.
// SafeC has no _Generic, so each selection becomes a match returning 0.
// Block-scoped types (struct S/enum E/union U) move to item level (E399);
// enum-typed fields fail, so E is only a tag name and no field holds it.
// foo() is a stub () -> i32 carrying the typeof(foo()) idea. main added.
struct S { i: i32 }
enum E { A }
union U { i: i32 }

type Arr12 = [12]i32;

fn foo() -> i32 { return 0; }

fn sel_int() -> i32 {
    var v: i32 = 0;
    match (0) {
        0 => { v = 0; }
        default => { v = 1; }
    }
    return v;
}

fn sel_tag() -> i32 { unsafe {
    var s: S = S { i: 0 };
    var u: U = U { i: 0 };
    var v: i32 = s.i + u.i;
    match (v) {
        0 => { v = 0; }
        default => { v = 1; }
    }
    var e: i32 = E.A as i32;
    return v + e;
} }

fn sel_arr() -> i32 {
    var a: Arr12 = [0, ..];
    var v: i32 = a[0];
    match (v) {
        0 => { v = 0; }
        default => { v = 1; }
    }
    return v;
}

fn sel_bad_paren() -> i32 {
    var v: i32 = 0;
    match (v) {
        0 => { v = 0; }
        default => { v = 1; }
    }
    return v;
}

fn sel_complex() -> i32 {
    var v: i32 = foo();
    return v;
}

fn sel_def_in_type() -> i32 {
    var v: i32 = 0;
    return v;
}

fn main() -> i32 {
    var r: i32 = sel_int();
    r += sel_tag();
    r += sel_arr();
    r += sel_bad_paren();
    r += sel_complex();
    r += sel_def_in_type();
    return r;
}
