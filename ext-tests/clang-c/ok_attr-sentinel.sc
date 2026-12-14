// source: refs/rust/src/llvm-project/clang/test/Sema/attr-sentinel.c
// tags: sema attributes
// review: ok
// c-note: upstream is -verify: __sentinel__ on variadic functions, where
// OK calls pass NULL/(void*)0 as the sentinel and expected-warning calls
// pass literal 0, no null, or too few variable arguments. SafeC has no
// variadic functions and no sentinel attribute, so each fooN becomes a
// fixed-arity i32 descriptor function (shorter calls padded with 0),
// a null pointer argument is encoded -1 while literal 0 stays 0, the
// "%s" format argument is encoded 9, and &a/&b/&c are encoded 1/2/3
// (a ptr local/deref does not lower in the C emitter; empty struct A
// gains dummy). The fn-pointer variables b/z/y in test2 (and global e)
// become direct descriptor functions. Every call from test1/test2 is
// kept in order, including the upstream-warning shapes, which are
// well-formed SafeC calls once the attribute is dropped. main is added
// for run acceptance; the C test has none (-fsyntax-only).
struct A { dummy: i32 }

fn foo1(x: i32, v1: i32, v2: i32, v3: i32, v4: i32) -> i32 {
    return x + v1 + v2 + v3 + v4;
}

fn foo5(x: i32, v1: i32, v2: i32, v3: i32) -> i32 {
    return x + v1 + v2 + v3;
}

fn foo6(x: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32) -> i32 {
    return x + v1 + v2 + v3 + v4 + v5 + v6;
}

fn foo7(x: i32, v1: i32) -> i32 {
    return x + v1;
}

fn foo10(x: i32) -> i32 {
    return x;
}

fn foo12(x: i32) -> i32 {
    return x;
}

fn b_fn(a: i32, f: i32, v1: i32, v2: i32, v3: i32) -> i32 {
    return a + f + v1 + v2 + v3;
}

fn z_fn(a: i32, f: i32, v1: i32, v2: i32, v3: i32) -> i32 {
    return a + f + v1 + v2 + v3;
}

fn y_fn(a: i32, f: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32) -> i32 {
    return a + f + v1 + v2 + v3 + v4 + v5 + v6;
}

fn test1() -> void {
    var a: A = A { dummy: 0 };
    var bb: A = A { dummy: 0 };
    var c: A = A { dummy: 0 };
    foo1(1, -1, 0, 0, 0);
    foo1(1, 0, 0, 0, 0);
    foo5(1, -1, 2, 0);
    foo5(1, 2, -1, 1);
    foo5(1, -1, 2, 1);
    foo6(1, 2, 3, 4, 5, 6, 7);
    foo6(1, -1, 3, 4, 5, 6, 7);
    foo7(1, 0);
    foo7(1, -1);
    foo12(1);
    foo1(3, 1, 2, 3, 0);
    foo1(3, 1, 2, 3, -1);
    foo1(1, 2, 0, 0, 0);
    if (a.dummy + bb.dummy + c.dummy == 0) { }
}

fn test2() -> void {
    b_fn(1, 9, -1, 0, 0);
    b_fn(1, 9, 0, 0, 0);
    z_fn(1, 9, 4, 1, 0);
    z_fn(1, 9, -1, 1, 0);
    y_fn(1, 9, 1, 2, 3, 4, 5, 6);
    y_fn(1, 9, -1, 3, 4, 5, 6, 7);
}

fn main() -> i32 {
    test1();
    test2();
    return 0;
}
