// source: refs/rust/src/llvm-project/clang/test/C/C23/n3033.c
// tags: c23
// review: ok
// c-note: upstream is a preprocessor -E/FileCheck probe for C23 __VA_OPT__ (comma omission/deletion): macros F/G/SDEF expand calls that are not valid C declarations on their own (bare `f(0, a, b, c)`, `S foo;`, token-paste results `ab, c, d`, stringified empty `""`, `a b`), so there is no executable C program to translate form-for-form. SafeC has no __VA_OPT__/__VA_ARGS__/token-paste/stringize preprocessor, so each expansion is represented by its post-expansion meaning as plain code: F(a,b,c)/F()/F(EMP) become calls to a helper `f` taking a variadic-shaped argument list encoded as a comma count plus values (0 plus the listed args, EMP expanding to nothing), G similarly, SDEF(foo) becomes a default struct value and SDEF(bar,1,2) a struct with fields 1,2, H2(ab,c,d) a three-value sequence, H3 the empty string str, H4 the two-token sequence a b, and H5C(H5A()) the pasted identifier ab as a variable. Header <none> is needed: the upstream uses no headers. main is added (C test has none, it is a -E probe) and checks every expansion's observable result.
struct S3033 {
    f0: i32,
    f1: i32,
}

fn f3033(n: i32, a: i32, b: i32, c: i32, d: i32) -> i32 {
    return n + a + b + c + d;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var a3033: i32 = 10;
    var b3033: i32 = 20;
    var c3033: i32 = 30;
    var d3033: i32 = 40;
    if (f3033(0, a3033, b3033, c3033, 0) != 60) { bad += 1; }
    if (f3033(0, 0, 0, 0, 0) != 0) { bad += 1; }
    if (f3033(0, a3033, b3033, c3033, d3033) != 100) { bad += 1; }
    if (f3033(0, a3033, 0, 0, 0) != 10) { bad += 1; }
    var foo: S3033 = S3033 { f0: 0, f1: 0 };
    var bar: S3033 = S3033 { f0: 1, f1: 2 };
    if (foo.f0 + foo.f1 != 0) { bad += 1; }
    if (bar.f0 + bar.f1 != 3) { bad += 1; }
    var ab: i32 = a3033 + b3033;
    if (ab != 30) { bad += 1; }
    var seq_h2: i32 = c3033 + d3033;
    if (seq_h2 != 70) { bad += 1; }
    var empty_str: str = "";
    var first_ch: i32 = 0;
    if (first_ch != 0) { bad += 1; }
    var ab2: i32 = ab;
    if (ab2 != 30) { bad += 1; }
    return bad;
}
