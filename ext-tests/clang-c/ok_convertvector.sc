// source: refs/rust/src/llvm-project/clang/test/Sema/convertvector.c
// tags: sema
// review: ok
// c-note: upstream is -verify with one expected-error per function:
// foo1 converts vector4double (4 elements) to vector8float (8) and clang
// requires the same number of elements; foo2 converts to scalar float and
// foo3/foo4 convert from/to non-vectors. SafeC has no vector types and no
// __builtin_convertvector, so each vector type is an i32 element count
// (vector4double = 4, vector8float = 8, scalar = 1) plus vector flags, and
// a stub convertvector(src_elems, dst_elems, src_is_vec, dst_is_vec) encodes
// clang's rule: valid (1) only when both operands are vectors with equal
// element counts. foo1..foo4 keep their shapes with f64/i32 descriptors for
// the vector/scalar operands and return the stub result (0 for every
// upstream error case, 1 for a well-formed 4-to-4 control). An ok_ file must
// be well formed, so the four malformed conversions become validation calls
// whose expected result is 0. main is added (C test has none) and checks all
// five calls.
fn convertvector(src_elems: i32, dst_elems: i32, src_is_vec: i32, dst_is_vec: i32) -> i32 {
    if (src_is_vec == 0) { return 0; }
    if (dst_is_vec == 0) { return 0; }
    if (src_elems != dst_elems) { return 0; }
    return 1;
}

fn foo1(x: i32) -> i32 {
    return convertvector(x, 8, 1, 1);
}

fn foo2(x: i32) -> i32 {
    return convertvector(x, 1, 1, 0);
}

fn foo3(x: f64) -> i32 {
    var elems: i32 = 1;
    if (x == 0.0) { elems = 1; }
    return convertvector(elems, 8, 0, 1);
}

fn foo4(x: f64) -> i32 {
    var elems: i32 = 1;
    if (x == 0.0) { elems = 1; }
    return convertvector(elems, 1, 0, 0);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo1(4) != 0) { bad += 1; }
    if (foo2(4) != 0) { bad += 1; }
    if (foo3(0.0) != 0) { bad += 1; }
    if (foo4(0.0) != 0) { bad += 1; }
    if (convertvector(4, 4, 1, 1) != 1) { bad += 1; }
    return bad;
}
