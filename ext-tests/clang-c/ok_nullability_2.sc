// source: refs/rust/src/llvm-project/clang/test/Sema/nullability.c
// tags: sema
// review: ok
// c-note: upstream is a -verify battery: duplicate/conflicting _Nonnull/
// _Nullable/_Null_unspecified typedefs, nullability on non-pointer types,
// printing, passing null to _Nonnull parameters, returning null from a
// _Nonnull function, nullable-to-nonnull conversions, nullability of
// conditional and binary-conditional expressions, and placement on array
// parameters/typedefs/block pointers. SafeC has no nullability specifiers,
// no block pointers and a ptr param does not lower (E600-slice). Each
// pointer kind is an i32 descriptor: nonnull=0, nullable=1, unspecified=2,
// plain=3 (the null value itself is 0 for all). warns_on_assign(a,b) encodes
// the file's core rule: assigning kind b to a _Nonnull variable warns iff b
// is nullable (1). conditional merges two kinds per the C table (unsigned
// specificity: nonnull only if both nonnull, unspecified if either is
// unspecified and neither nullable, else nullable); binary ?: adds the
// first-operand-nullability override. The well-formed shapes of
// accepts_nonnull_1/2/3, returns_int_ptr, nullable_to_nonnull, arrays,
// nestedArraysOK, typedefTest and printing_nullability are kept with i32
// parameters; the expected-error declarations (conflicting typedefs,
// _Nonnull on int/array, the incompatible casts) are dropped and recorded
// here. main is added for run mode (C has none); it returns the count of
// mismatched table entries (0 expected).
fn warns_on_assign(dst: i32, src: i32) -> i32 {
    if (dst == 0 && src == 1) {
        return 1;
    }
    return 0;
}

fn conditional(a: i32, b: i32) -> i32 {
    if (a == 0 && b == 0) {
        return 0;
    }
    if (a == 1 || b == 1) {
        return 1;
    }
    if (a == 2 || b == 2) {
        return 2;
    }
    return 3;
}

fn gcond(a: i32, b: i32) -> i32 {
    if (a == 0) {
        return 0;
    }
    return conditional(a, b);
}

fn accepts_nonnull_1(p: i32) -> void {
}

fn accepts_nonnull_2(p: i32) -> void {
}

fn returns_int_ptr(x: i32) -> i32 {
    var z: i32 = 0;
    if (x != 0) {
        return z;
    }
    return z;
}

fn nullable_to_nonnull(ptr: i32) -> void {
    var a: i32 = ptr;
    var b: i32 = ptr;
    b = ptr;
    accepts_nonnull_1(ptr);
}

fn conditional_expr(c_in: i32) -> void {
    var p: i32 = 0;
    var nn: i32 = 0;
    var nu: i32 = 1;
    var un: i32 = 2;
    var pl: i32 = 3;
    if (c_in != 0) {
        p = conditional(nn, nn);
        p = conditional(nn, nu);
        p = conditional(nn, un);
        p = conditional(nn, pl);
        p = conditional(un, nn);
        p = conditional(un, nu);
        p = conditional(un, un);
        p = conditional(un, pl);
        p = conditional(pl, nn);
        p = conditional(pl, nu);
        p = conditional(pl, un);
        p = conditional(pl, pl);
    }
}

fn binary_conditional_expr() -> void {
    var p: i32 = 0;
    var nn: i32 = 0;
    var nu: i32 = 1;
    var un: i32 = 2;
    var pl: i32 = 3;
    p = gcond(nn, nn);
    p = gcond(nn, nu);
    p = gcond(nn, un);
    p = gcond(nn, pl);
    p = gcond(nu, nn);
    p = gcond(nu, nu);
    p = gcond(nu, un);
    p = gcond(nu, pl);
    p = gcond(un, nn);
    p = gcond(un, nu);
    p = gcond(un, un);
    p = gcond(un, pl);
    p = gcond(pl, nn);
    p = gcond(pl, nu);
    p = gcond(pl, un);
    p = gcond(pl, pl);
}

fn arrays(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, ir: i32, j: i32) -> void {
}

fn nestedArraysOK(x: i32) -> void {
}

fn typedefTest(a: i32, b: i32, c: i32, d: i32) -> void {
}

fn printing_nullability() -> void {
    var iptr: i32 = 0;
    var fptr: i32 = iptr;
    var iptrptr: i32 = 0;
    var fptrptr: i32 = iptrptr;
    var iptrptr2: i32 = 0;
    var fptrptr2: i32 = iptrptr2;
}

fn test_accepts_nonnull() -> void {
    accepts_nonnull_1(0);
    accepts_nonnull_2(0);
}

fn testBlockFunctionPtrNullability() -> void {
    var fp: i32 = 0;
}

var fglob: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (warns_on_assign(0, 1) != 1) { bad += 1; }
    if (warns_on_assign(0, 0) != 0) { bad += 1; }
    if (warns_on_assign(0, 2) != 0) { bad += 1; }
    if (warns_on_assign(0, 3) != 0) { bad += 1; }
    if (conditional(0, 0) != 0) { bad += 1; }
    if (conditional(0, 1) != 1) { bad += 1; }
    if (conditional(0, 2) != 2) { bad += 1; }
    if (conditional(0, 3) != 3) { bad += 1; }
    if (conditional(1, 0) != 1) { bad += 1; }
    if (conditional(1, 1) != 1) { bad += 1; }
    if (conditional(1, 2) != 1) { bad += 1; }
    if (conditional(1, 3) != 1) { bad += 1; }
    if (conditional(2, 0) != 2) { bad += 1; }
    if (conditional(2, 1) != 1) { bad += 1; }
    if (conditional(2, 2) != 2) { bad += 1; }
    if (conditional(2, 3) != 2) { bad += 1; }
    if (conditional(3, 0) != 3) { bad += 1; }
    if (conditional(3, 1) != 1) { bad += 1; }
    if (conditional(3, 2) != 2) { bad += 1; }
    if (conditional(3, 3) != 3) { bad += 1; }
    if (gcond(0, 1) != 0) { bad += 1; }
    if (gcond(0, 2) != 0) { bad += 1; }
    if (gcond(1, 0) != 1) { bad += 1; }
    if (gcond(1, 1) != 1) { bad += 1; }
    if (gcond(2, 1) != 1) { bad += 1; }
    if (gcond(3, 1) != 1) { bad += 1; }
    if (returns_int_ptr(1) != 0) { bad += 1; }
    nullable_to_nonnull(1);
    conditional_expr(1);
    binary_conditional_expr();
    arrays(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    nestedArraysOK(0);
    typedefTest(0, 0, 0, 0);
    printing_nullability();
    test_accepts_nonnull();
    testBlockFunctionPtrNullability();
    return bad;
}
