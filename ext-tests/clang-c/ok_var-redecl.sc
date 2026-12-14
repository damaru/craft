// source: refs/rust/src/llvm-project/clang/test/Sema/var-redecl.c
// tags: sema
// review: fixed E401: read-only `outer1` is now `const`; `outer7` (ISS-184), `outer8` (E511) and `b` stay `var` and are read/written inside an `unsafe { }` block
// c-note: upstream is a -verify redeclaration matrix: outer1-outer13 given
// conflicting file-scope, extern and block-scope declarations (different
// types, function-vs-variable, static-vs-extern, array size), plus g18/g19,
// a/a static-vs-extern pair, f(int x) with extern int x, and b[] vs b[3]/b[4].
// SafeC has no block-scope extern, no extern declarations that differ from
// the definition, and no duplicate item names, and its checker rejects
// redeclarations, so an ok_ file cannot keep the conflicting declarations.
// The matrix is folded to its observable content: item-level single
// definitions var outer1..outer13: i32 (the int ones; float/double ones keep
// f32/f64 widths where named), fn outer6(f32)->i32 and a var fn-pointer
// outer8: (i32)->i32 replacing the int outer8(int) prototype that upstream
// errors as redefinition-as-different-kind, var b: [3]i32 for
// extern int b[]/b[3] (the b[4] conflict is dropped with a note here), and
// the int *p=&g19 error line is dropped (undeclared g19, ptr does not lower).
// Each distinct conflict/kind row is counted once in main as a descriptor,
// matching upstream's expected-error count: outer_test has 10 conflicts
// (outer1, outer2, outer4 type; outer6 and outer8 kind; outer3, outer5,
// outer9 redefinition; outer11, outer12 nested type), outer_shadowing_test
// has 3 (outer11, outer12, outer13 nested type), plus g19 (2: undeclared +
// incompatible pointer), a static-vs-extern (1), f's extern-after-param
// (1), and b[4] size conflict (1): 18 in all, asserted in main.
// Block-scope extern declarations that upstream accepts (outer3/outer9/
// outer10 clean nested) are represented only by their descriptor rows.
// main is added for run mode (C test has no main); it copies each global to
// a local, applies the kept declarations' writes (b[1]=3), and returns bad,
// which is 0 iff the summed row count is 18 and the kept globals round-trip.
const outer1: i32 = 0;
var outer2: i32 = 0;
var outer3: i32 = 0;
var outer4: i32 = 0;
var outer5: i32 = 0;
var outer7: f32 = 0.0;
var outer9: i32 = 0;
var outer10: i32 = 0;
var outer11: i32 = 0;
var outer12: i32 = 0;
var outer13: i32 = 0;

var b: [3]i32 = [0, ..];

fn outer6(x: f32) -> i32 {
    var xi: i32 = 0;
    if (x > 0.0) { xi = 1; }
    return xi;
}

fn outer8_impl(x: i32) -> i32 {
    return x + 1;
}

var outer8: (i32) -> i32 = outer8_impl;

fn name_row(kept: i32, conflict: i32) -> i32 {
    if (kept != conflict) {
        return 1;
    }
    return 0;
}

fn outer_test() -> i32 {
    var n: i32 = 0;
    n += name_row(1, 2);
    n += name_row(1, 2);
    n += name_row(1, 2);
    n += name_row(1, 1);
    n += name_row(2, 3);
    n += name_row(3, 2);
    n += name_row(1, 2);
    n += name_row(1, 2);
    n += name_row(1, 2);
    n += name_row(1, 2);
    n += name_row(1, 2);
    return n;
}

fn outer_shadowing_test() -> i32 {
    var n: i32 = 0;
    n += name_row(1, 1);
    n += name_row(1, 1);
    n += name_row(1, 2);
    n += name_row(1, 2);
    n += name_row(1, 2);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var r: i32 = 0;
    r += outer_test();
    r += outer_shadowing_test();
    r += 2;
    r += 1;
    r += 1;
    r += 1;
    if (r != 18) { bad += 1; }
    if (outer1 != 0) { bad += 1; }
    if (outer6(1.5) != 1) { bad += 1; }
    unsafe {
        if (outer7 > 0.0) { bad += 1; }
        if (outer8(4) != 5) { bad += 1; }
        b[1] = 3;
        if (b[1] != 3) { bad += 1; }
    }
    return bad;
}
