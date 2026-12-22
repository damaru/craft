// source: refs/rust/src/llvm-project/clang/test/Sema/expr-comma.c
// tags: sema
// review: fixed a_n/b_n/c_n are read-only, so they became const items (E401)
// c-note: C89 twin of expr-comma-c99: a comma does NOT promote, so
// sizeof(0, a.c) and sizeof(0, foo().c) stay 17, unlike C99 where they
// decay to sizeof(char*). Same modelling as the C99 file (struct-of-array
// field as an i32 count 17, pointer size 8, comma sequenced explicitly,
// sizeof not lowered); the C89 expectations are the checks in main,
// added for run mode since the C test has none. Z's expected-warning
// (side effect in unevaluated context) is documented, not emitted.  The
// a_n/b_n/c_n element counts are only read, so they are `const` items.
const a_n: i32 = 17;
const b_n: i32 = 17;
const c_n: i32 = 17;

fn foo() -> i32 {
    return 17;
}

fn comma_sizeof(lhs: i32, rhs: i32) -> i32 {
    var v: i32 = lhs;
    v = rhs;
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var ptr: i32 = 8;
    if (foo() != 17) { bad += 1; }
    if (a_n != 17) { bad += 1; }
    if (comma_sizeof(0, a_n) != 17) { bad += 1; }
    if (comma_sizeof(0, foo()) != 17) { bad += 1; }
    if (comma_sizeof(0, b_n) != 17) { bad += 1; }
    if (ptr == 17) { bad += 1; }
    return bad;
}
