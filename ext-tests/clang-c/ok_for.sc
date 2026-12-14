// source: refs/rust/src/llvm-project/clang/test/Sema/for.c
// tags: sema c11 c23
// review: ok
// c-note: upstream is -fsyntax-only -verify for c11 and c23: it checks
// that non-variable and non-local declarations in a for-init are C23
// extensions (warnings only, no errors) and that _Static_assert in a
// for-init is fine. SafeC for loops only take a var/assignment init, so
// every bN keeps its name and becomes an ordinary stub fn -> i32 returning
// 0: the function-pointer / function / typedef / struct-type for-inits
// (b1/b2/b4/b7/b10) declare nothing executable and keep an empty body;
// the static and _Thread_local struct variables (b3/b8/b11) become a
// local struct S var (block-scoped type E399 avoided by hoisting S to
// item level; enum-typed for-init variable b6 becomes an i32 local since
// enum-typed fields/locals fail); b5/b6/b8/b11 keep their condition
// expression shape on the local (s.i / ten); b9's function-pointer
// for-init with a struct parameter becomes an i32 descriptor parameter
// tested against 0; b12's _Static_assert for-init becomes a while (1==1)
// loop with a counter break (true unlowered in while). The __has_feature
// #if takes the thread_local branch as plain code. main is added
// (upstream is -fsyntax-only) calling every bN and summing.
struct S { i: i32 }

enum E { zero, ten }

fn b1() -> i32 { return 0; }

fn b2() -> i32 { return 0; }

fn b3() -> i32 {
    var f: i32 = 0;
    if (f != 0) { return 1; }
    return 0;
}

fn b4() -> i32 { return 0; }

fn b5() -> i32 {
    var s: S = S { i: 0 };
    if (s.i != 0) { return 1; }
    return 0;
}

fn b6() -> i32 {
    var i: i32 = 10;
    if (i != 10) { return 1; }
    return 0;
}

fn b7() -> i32 { return 0; }

fn b8() -> i32 {
    var s: S = S { i: 0 };
    if (s.i != 0) { return 1; }
    return 0;
}

fn b9(s: i32) -> i32 {
    if (s != 0) { return 1; }
    return 0;
}

fn b10() -> i32 { return 0; }

fn b11() -> i32 {
    var s: S = S { i: 0 };
    if (s.i != 0) { return 1; }
    return 0;
}

fn b12() -> i32 {
    var n: i32 = 0;
    while (1 == 1) {
        n += 1;
        if (n >= 1) { break; }
    }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += b1();
    bad += b2();
    bad += b3();
    bad += b4();
    bad += b5();
    bad += b6();
    bad += b7();
    bad += b8();
    bad += b9(0);
    bad += b10();
    bad += b11();
    if (b12() != 1) { bad += 1; }
    return bad;
}
