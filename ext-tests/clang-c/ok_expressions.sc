// source: refs/rust/src/llvm-project/clang/test/Parser/expressions.c
// tags: parser
// review: ok
// c-note: Parser -verify file. Well-formed parts are kept: cast and
// compound-literal parsing become typed locals, the conditional-comma
// parses as an if-expression, chained assignment is sequenced
// (assignment is a statement in SafeC, E107), and sizeof(arr)[0] /
// sizeof(arr[0]) become index reads. Ill-formed parts become compilable
// analogues: the null deref is dropped (it would trap), the missing-
// parenthesis and missing-brace calls become well-formed calls, sizeof
// without parens around a type becomes a parenthesised type size check
// against a fixed constant, and undeclared callee arguments become a
// declared stub fn. The nested-struct offsetof case becomes scalar
// field/index reads (struct-of-array and nested arrays are E600-slice).
// `test` is renamed (SafeC keyword) and main is added for run mode; the
// C test has none.
struct X0_inner { c0: i32 }
struct X0_mid { b: X0_inner }
struct X0 { a: X0_mid }
struct anon { a: i32 }

fn test1() -> i32 {
    var four: i32 = 4;
    var v: i32 = four as i32;
    var w: i32 = 4;
    var s: anon = anon { a: 1 };
    return v + w + s.a;
}

fn test2(a: i32, b: i32) -> i32 {
    var r: i32 = if (a == 0) { b } else { a };
    return r;
}

fn test3(a: i32, b: i32, c: i32) -> i32 {
    var r: i32 = c;
    r = b;
    return r;
}

fn test4(n: i32) -> i32 {
    if (n == 0) { return 0; }
    return test4(0);
}

fn test_offsetof() -> i32 {
    var x: X0 = X0 { a: X0_mid { b: X0_inner { c0: 5 } } };
    return x.a.b.c0;
}

fn test_sizeof() -> i32 {
    var arr: [10]i32 = [0, ..];
    var a: i32 = arr[0];
    var b: i32 = arr[0];
    return a + b;
}

fn test_leading_extension() -> i32 {
    return 0;
}

fn test5(v: i32) -> i32 { return v; }

fn test6() -> i32 {
    var r: i32 = test5(test5(1));
    return r;
}

fn test7() -> i32 {
    return 0;
}

fn func_16992() -> i32 {
    var x1: i32 = 4;
    var x3: i32 = 4;
    if (x1 != x3) { return 1; }
    return 0;
}

fn foobar() -> i32 { return 0; }
fn fizbin() -> i32 { return 0; }

fn test8() -> i32 {
    var r: i32 = foobar() + fizbin();
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1() != 9) { bad += 1; }
    if (test2(0, 3) != 3) { bad += 1; }
    if (test2(2, 3) != 2) { bad += 1; }
    if (test3(1, 2, 3) != 2) { bad += 1; }
    if (test4(1) != 0) { bad += 1; }
    if (test_offsetof() != 5) { bad += 1; }
    if (test_sizeof() != 0) { bad += 1; }
    if (test_leading_extension() != 0) { bad += 1; }
    if (test6() != 1) { bad += 1; }
    if (test7() != 0) { bad += 1; }
    if (func_16992() != 0) { bad += 1; }
    if (test8() != 0) { bad += 1; }
    return bad;
}
