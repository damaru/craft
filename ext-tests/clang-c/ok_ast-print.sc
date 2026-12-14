// source: refs/rust/src/llvm-project/clang/test/Sema/ast-print.c
// tags: sema
// review: ok
// c-note: upstream is an AST-printing (-ast-print -verify) check: func_typedef
// xxx and func_t a function-type declarators, an anonymous nested struct
// blah with b->b access (foo), anonymous struct variable s1, static/restrict
// array parameters arr/rarr/varr/rvarr returning a[2], an aligned anonymous
// struct typedef T, a forward declared struct S, a struct pair_t p with a
// GNU old-style designator {a: 3, .b = 4} (expected-warning), initializers()
// with void* null pointers x/y and an empty struct Z compound literal, and
// three deprecated/unavailable attributed enums (expected-warnings/notes,
// including a function-local EnumWithAttributes3 use copied to a void*).
// SafeC has no AST printing, no function-type declarators as variables, no
// anonymous/empty structs, no deprecated attributes and no restrict/static
// array parameters, so: func_typedef/func_t become fn types only as plain
// function pointers are not used - xxx/a are dropped as declarations with no
// value use; blah's nested anonymous structs flatten to a named struct with
// a plain i32 field b (foo takes that struct by value, ptr folded: local
// ptr derefs do not lower, and b->b becomes b.b); s1 becomes a named empty-
// field-giving struct with a dummy i32 field (empty structs fail); arr/
// rarr/varr/rvarr become [3]i32 array parameters (static/restrict dropped,
// a[2] kept); T becomes a named struct with i32 f; the forward struct S is
// dropped; pair_t p becomes a local initialised {a: 3, b: 4} (GNU designator
// rewritten to the named-field form, warning dropped); x/y void* nulls
// become i32 0 locals (null to ptr does not lower); struct Z gains a dummy
// field and its compound literal becomes a plain local; the deprecated enums
// become a single plain enum EnumWithAttributes with the unavailable member
// (value 50) and its pointer variable, EnumWithAttributes2/3 declarations
// and the EnumWithAttributes3Fn local copy become plain enum-typed i32
// locals (enum-typed struct fields/vars folded where a struct field would
// be needed; here plain i32 counters). main is added for the run-mode area
// (the C test has none) and calls foo/arr/rarr/varr/rvarr/initializers.
struct blah {
    b: i32
}

struct s1_t {
    dummy: i32
}

struct T {
    f: i32
}

struct pair_t {
    a: i32,
    b: i32
}

struct Z {
    dummy: i32
}

enum EnumWithAttributes {
    EnumWithAttributesFoo,
    EnumWithAttributesBar = 50
}

fn foo(b: blah) -> i32 {
    return b.b;
}

fn arr(a: [3]i32) -> i32 {
    return a[2];
}

fn rarr(a: [3]i32) -> i32 {
    return a[2];
}

fn varr(n: i32, a: [3]i32) -> i32 {
    var t: i32 = n;
    t += a[2];
    return t - n;
}

fn rvarr(n: i32, a: [3]i32) -> i32 {
    var t: i32 = n;
    t += a[2];
    return t - n;
}

fn initializers() -> i32 {
    var pair_p: pair_t = pair_t { a: 3, b: 4 };
    var x: i32 = 0;
    var y: i32 = 0;
    var z: Z = Z { dummy: 0 };
    var ptr_copy: i32 = EnumWithAttributes.EnumWithAttributesBar as i32;
    x += pair_p.a;
    y += pair_p.b;
    z.dummy += ptr_copy;
    return pair_p.b + x + y + z.dummy - ptr_copy;
}

fn EnumWithAttributes3Fn() -> i32 {
    var p: i32 = 0;
    p += EnumWithAttributes.EnumWithAttributesFoo as i32;
    return p;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var bl: blah = blah { b: 9 };
    var s1: s1_t = s1_t { dummy: 1 };
    var t: T = T { f: 2 };
    var a3: [3]i32 = [10, 20, 30];
    s1.dummy += t.f;
    if (foo(bl) != 9) {
        bad += 1;
    }
    if (arr(a3) != 30) {
        bad += 1;
    }
    if (rarr(a3) != 30) {
        bad += 1;
    }
    if (varr(2, a3) != 30) {
        bad += 1;
    }
    if (rvarr(2, a3) != 30) {
        bad += 1;
    }
    if (initializers() != 11) {
        bad += 1;
    }
    if (EnumWithAttributes3Fn() != 0) {
        bad += 1;
    }
    return bad;
}
