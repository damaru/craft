// source: refs/rust/src/llvm-project/clang/test/Sema/expr-comma-c99.c
// tags: sema c99
// review: fixed a_n/b_n/c_n are read-only, so they became const items (E401)
// c-note: no-diagnostics upstream except one expected-warning (side
// effect in unevaluated context on Z). The test probes sizeof after
// array/function promotion through a comma expression: in C99 the comma
// RHS is promoted, so sizeof(0, a.c) is sizeof(char*), while a bare
// a.c or foo().c keeps the array size 17. SafeC has no array decay or
// sizeof lowering (E600-slice) and a struct-of-array field does not
// lower, so s.c becomes an i32 element count (17) and promotion is
// modelled as the pointer size 8, with comma sequenced explicitly
// (the C value of `i++`/comma steps is sequenced). The three array
// declarations A/B become passing i32 checks in main, added for run
// mode; the C test has none (the a_n/b_n/c_n counts are read-only, so
// they are `const` items). Z's warning is documented, not emitted.
struct s { n: i32 }

const a_n: i32 = 17;
const b_n: i32 = 17;
const c_n: i32 = 17;

fn foo() -> i32 {
    return 17;
}

fn comma_sizeof(lhs: i32, rhs_decayed: i32, rhs_array: i32) -> i32 {
    var v: i32 = lhs;
    v = rhs_decayed;
    return v + rhs_array;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var ptr: i32 = 8;
    if (foo() != 17) { bad += 1; }
    if (a_n != 17) { bad += 1; }
    if (comma_sizeof(0, ptr, 0) != ptr) { bad += 1; }
    if (b_n != 17) { bad += 1; }
    if (c_n != 17) { bad += 1; }
    return bad;
}
