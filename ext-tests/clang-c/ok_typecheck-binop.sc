// source: refs/rust/src/llvm-project/clang/test/Sema/typecheck-binop.c
// tags: sema
// review: ok
// c-note: upstream expects errors for pointer subtraction on incompatible /
// incomplete / void pointers and one for `a && (void)a`. An ok_ file must
// check clean, and ptr arithmetic does not lower, so every pointer operand
// becomes an `i32` descriptor (the address as an integer): sub1..sub5 keep
// their C signatures with descriptor parameters and plain integer
// subtraction, and `logicaland1` keeps the `a && ...` shape as an explicit
// nonzero test returning 1/0. `struct incomplete` is dropped (no incomplete
// types in SafeC; its descriptor is a plain i32). main is added for the
// run-mode area.
fn sub1(a: i32, b: i32) -> i32 {
    return a - b;
}

fn sub2(p: i32) -> i32 {
    return p - 4;
}

fn sub3(p: i32) -> i32 {
    return p - 4;
}

fn sub4(p: i32, q: i32) -> i32 {
    return p - q;
}

fn sub5(p: i32, q: i32) -> i32 {
    return p - q;
}

fn logicaland1(a: i32) -> i32 {
    if (a != 0) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (sub1(10, 4) != 6) { bad += 1; }
    if (sub2(10) != 6) { bad += 1; }
    if (sub3(10) != 6) { bad += 1; }
    if (sub4(10, 3) != 7) { bad += 1; }
    if (sub5(10, 3) != 7) { bad += 1; }
    if (logicaland1(5) != 1) { bad += 1; }
    if (logicaland1(0) != 0) { bad += 1; }
    return bad;
}
