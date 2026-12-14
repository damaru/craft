// source: refs/rust/src/llvm-project/clang/test/Sema/assume.c
// tags: sema c23
// review: ok
// c-note: upstream (-std=c23) checks the clang::assume attribute: the three
// static_asserts on __has_c_attribute(clang::assume) vs assume, the smoke
// tests __attribute__((assume(true))) and [[clang::assume(true)]], the
// expected-errors for missing/empty arguments, the expected-warnings for
// side-effecting arguments (n++), and the expected-errors for applying the
// attribute to a declaration (int x / int y). SafeC has no attributes, no
// static_assert and no __has_c_attribute, so the conformance checks drop
// out: test keeps its int parameter (renamed test_fn because `test` is
// reserved in SafeC, E114), the assume statements become plain touches of n
// (true folded to 0/1 comparisons with no effect, n++ sequenced as n+=1 with
// the value unused exactly as upstream discards it), and the attribute-on-
// declaration errors become plain well-formed declarations. ok_ must check
// clean, so the error/warning forms are not reproduced. main is added for
// the run-mode area (the C test has none) and calls test_fn.
fn test_fn(narg: i32) -> i32 {
    var n: i32 = narg;
    var side: i32 = 0;
    if (1 == 1) {
        side += 1;
    }
    if (1 == 1) {
        side += 1;
    }
    n += 1;
    n += 1;
    var x: i32 = 0;
    var y: i32 = 0;
    x += n;
    y += x;
    return side + y;
}

fn main() -> i32 {
    if (test_fn(5) != 9) {
        return 1;
    }
    return 0;
}
