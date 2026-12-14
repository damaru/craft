// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-fpclassification.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (plus an -ast-dump FileCheck run
// under AST_CHECK). The only well-formed calls are the two __builtin_fpclassify
// (float and double forms) and the two __builtin_isfinite calls; the three
// expected-errors (a struct S passed where an int class is wanted, an int as
// the classified argument, and __builtin_isfinite on an int) are dropped so the
// ok_ test checks clean. The AST_CHECK FileCheck expectations inspect clang's
// implicit casts and have no SafeC equivalent. __builtin_fpclassify becomes a
// stub fn fpclassify(x, c1, c2, c3, c4, y) -> i32 returning 0; passing an int
// where the trailing double belongs is kept by widening that argument to f64
// (implicit int->double is not typed in SafeC), and `usage` keeps its
// (float, int, double) parameters. `struct S {}` becomes S with a dummy i32
// field (empty structs fail); it is only declared, as in C. main is added;
// usage is called once with dummy values (0.0 float, 0 int, 0.0 double).
struct S { dummy: i32 }

fn fpclassify(x: f64, c1: i32, c2: i32, c3: i32, c4: i32, y: f64) -> i32 {
    return 0;
}

fn builtin_isfinite_f(x: f32) -> i32 { return 1; }

fn builtin_isfinite_d(x: f64) -> i32 { return 1; }

fn usage(f: f32, i: i32, d: f64) -> i32 {
    var r: i32 = 0;
    r += fpclassify(d, 1, i, i, 3, d);
    r += fpclassify(f as f64, 1, i, i, 3, f as f64);
    r += builtin_isfinite_f(f);
    r += builtin_isfinite_d(d);
    return r;
}

fn main() -> i32 {
    if (usage(0.0, 0, 0.0) != 2) { return 1; }
    return 0;
}
