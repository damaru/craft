// source: refs/rust/src/llvm-project/clang/test/Parser/builtin_classify_type.c
// tags: parser
// review: ok
// c-note: upstream checks that __builtin_classify_type directly classifies
// int/float/double/struct while a parenthesised or dereferenced spelling is
// an error. SafeC has no __builtin_classify_type, so classify_type is a
// plain overload-shaped helper keyed by a tag constant (1 int, 2 float,
// 3 double, 4 struct): the four main() assignments become calls with the
// tag of each declared variable. The two static array sizes and the
// error spelling are dropped (SafeC classifies no types and array sizes
// here are literals). main keeps the C test's main; it returns 0 because
// the C original returns its uninitialised result local. SafeC needs an
// initial value, so the locals are zero-initialised.
struct foo { a: i32 }

fn classify_type(tag: i32) -> i32 {
    return tag;
}

fn main() -> i32 {
    var a: i32 = 0;
    var b: f32 = 0.0;
    var d: f64 = 0.0;
    var s: foo = foo { a: 0 };

    var result: i32 = 0;
    result = classify_type(1);
    result = classify_type(2);
    result = classify_type(3);
    result = classify_type(4);
    if (a != 0) { return 1; }
    if (s.a != 0) { return 2; }
    if (result != 4) { return 3; }
    return 0;
}
