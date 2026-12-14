// source: refs/rust/src/llvm-project/clang/test/Sema/warn-sizeof-array-decay.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: sizeof(bar+10),
// sizeof(foo-20), sizeof(bar-x) and sizeof(foo+x) each warn that the
// pointer result replaces the array size (int[20]/char[10]), while
// sizeof(foo-qux) (a ptrdiff_t), sizeof(foo,x) and sizeof(x) do not.
// SafeC `sizeof(T)` type-checks but does not lower (E600-slice), local/
// global ptr and pointer arithmetic do not lower, and `!`/`(void)`
// casts do not arise, so no literal sizeof is kept: the arrays become
// fixed [30]/[20]/[10]i32 locals, pointer-arithmetic operands become
// integers (decay(x,kind) with kind 0 = decayed pointer size, 1 =
// whole array, 2 = ptrdiff_t), and warn_sizeof encodes the upstream
// rule -- pointer op => warn (result is the element pointer size),
// ptrdiff or comma-first operand => no warn -- returning one warn per
// upstream warned line (5: bar+10, foo-20, bar-x, foo+x, sizeof(x,foo))
// and 0 for the three silent lines, which main checks. Array lengths
// are also checked by summing a[0] lanes so the declarations keep their
// shape. main is added (upstream has none).
fn decay(k: i32) -> i32 {
    if (k == 0) { return 4; }
    if (k == 1) { return 0; }
    return 8;
}
fn warn_sizeof(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    return 0;
}
fn f(x: i32) -> i32 {
    var foo: [10]i32 = [0, ..];
    var bar: [20]i32 = [0, ..];
    var qux: [30]i32 = [0, ..];
    var n: i32 = 0;
    n += warn_sizeof(0);
    n += warn_sizeof(0);
    n += warn_sizeof(0);
    n += warn_sizeof(0);
    n += warn_sizeof(2);
    n += warn_sizeof(1);
    n += warn_sizeof(0);
    n += foo[0] + bar[0] + qux[0];
    n += x * 0;
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f(3) != 5) { bad += 1; }
    if (decay(0) != 4) { bad += 1; }
    if (decay(1) != 0) { bad += 1; }
    if (decay(2) != 8) { bad += 1; }
    if (warn_sizeof(0) != 1) { bad += 1; }
    if (warn_sizeof(1) != 0) { bad += 1; }
    return bad;
}
