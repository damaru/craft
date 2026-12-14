// source: refs/rust/src/llvm-project/clang/test/Sema/warn-shift-negative.c
// tags: sema
// review: ok
// c-note: upstream is -Wshift-count-negative -verify: `a << i` with
// `const int i = -1` carries one expected-warning "shift count is
// negative". SafeC traps on a negative shift count at run time
// ("shift amount out of range"), and a warning has no surface in
// SafeC, so the ok_ file is well formed: the shift is kept only under
// a non-negative guard and the negative case returns a sentinel, with
// the count taken from the same const -1 so the shape (const count,
// use as shift) is preserved where it can run. f(a) therefore returns
// a<<2 for the reachable positive-count path via g(), and f itself
// reports the negative count as -1000+a. main is added (upstream has
// none) and checks both paths.
const i: i32 = -1;
fn g(a: i32, n: i32) -> i32 {
    if (n < 0) { return 0 - 1000 + a; }
    return a << n;
}
fn f(a: i32) -> i32 {
    return g(a, i);
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f(2) != -998) { bad += 1; }
    if (g(3, 2) != 12) { bad += 1; }
    if (g(5, 0) != 5) { bad += 1; }
    if (g(5, -1) != -995) { bad += 1; }
    return bad;
}
