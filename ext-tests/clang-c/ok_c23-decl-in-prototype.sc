// source: refs/rust/src/llvm-project/clang/test/Sema/c23-decl-in-prototype.c
// tags: sema c23
// review: ok
// c-note: upstream is -verify: a prototype-scoped incomplete tag warns
// ("will not be visible outside"), a complete tag in a prototype is clean,
// and a conflicting redefinition of nested struct B (field j vs glorx) is an
// expected-error. SafeC items are all file-scope (no prototype-scoped tags),
// so `void f(struct Incomplete)` becomes an i32-sink fn f; `void g(struct
// Complete{int x})` becomes g taking the file-scope struct Complete; struct
// A (with nested B.b) becomes two file-scope structs A and B_in_A with an
// i32 field standing in for the nested tag; `void complicated(struct A{...})`
// (same shape, clean) becomes complicated taking A; and `also_complicated`
// (the conflicting redefinition, expected-error) is made well formed by
// taking a separate struct A2 whose field is named glorx, keeping the shape
// without the clash. The nested-struct field `b` of type B cannot be a
// struct field holding a struct value by type name in this subset without
// more machinery, so A.b is i32 and A2.b is i32. main is added (C test has
// none) and exercises the fields.
struct Incomplete {
    x: i32
}

struct Complete {
    x: i32
}

struct B_in_A {
    j: i32
}

struct A {
    b: i32
}

struct B_in_A2 {
    glorx: i32
}

struct A2 {
    b: i32
}

fn f(v: i32) -> i32 {
    return v;
}

fn g(v: Complete) -> i32 {
    return v.x;
}

fn complicated(v: A) -> i32 {
    return v.b;
}

fn also_complicated(v: A2) -> i32 {
    var inner: B_in_A2 = B_in_A2 { glorx: 5 };
    return v.b + inner.glorx;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var inc: Incomplete = Incomplete { x: 1 };
    var cmp: Complete = Complete { x: 2 };
    var av: A = A { b: 3 };
    var a2v: A2 = A2 { b: 4 };
    if (f(inc.x) != 1) { bad += 1; }
    if (g(cmp) != 2) { bad += 1; }
    if (complicated(av) != 3) { bad += 1; }
    if (also_complicated(a2v) != 9) { bad += 1; }
    return bad;
}
