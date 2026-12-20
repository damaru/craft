// source: refs/rust/src/llvm-project/clang/test/Sema/MicrosoftAnonymousStructs.c
// tags: sema ms-extensions
// review: ok
// c-note: under -fms-anonymous-structs the anonymous members are promoted into
// the enclosing struct, so var.a, var.b, var.f and var.g name nested fields.
// SafeC has no anonymous struct or union members, so each nested type gets a
// named field (n1, n3) and the promoted accesses become var.n1.a, var.n3.f and
// var.n3.g. The NESTED1 and union_mem members are rewritten the same way, and
// main is added for the run-mode area.
struct union_mem {
    g: c_long,
}

struct nested1 {
    a: c_long,
}

type NESTED1 = nested1;

struct nested2 {
    b: c_long,
    n1: NESTED1,
}

union nested3 {
    f: c_long,
    n2: union_mem,
}

type NESTED3 = nested3;

struct test_s {
    c: i32,
    n1: nested2,
    n3: NESTED3,
}

struct nested5 {
    e: c_long,
}

struct nested4 {
    d: c_long,
    n5: nested5,
}

fn foo() -> c_long { unsafe {
    var v: test_s = test_s {
        c: 1,
        n1: nested2 { b: 2, n1: nested1 { a: 3 } },
        n3: nested3 { f: 4, n2: union_mem { g: 5 } },
    };
    var c: i32 = v.c;
    var a: c_long = v.n1.n1.a;
    var b: c_long = v.n1.b;
    var f: c_long = v.n3.f;
    var g: c_long = v.n3.n2.g;
    return a + b + f + g + (c as c_long);
} }

fn main() -> i32 {
    // Upstream is -fsyntax-only; the sum depends on union aliasing, so only the
    // accesses are exercised.
    foo();
    return 0;
}
