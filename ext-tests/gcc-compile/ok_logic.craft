// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/logic.c
// tags: portable c89
// c-note: K&R definitions normalised; the dereferences sit in unsafe blocks.
// c-note: Integer mask tests become != 0 predicates. The --x for-loop
// c-note: conditions are rewritten as one decrement before the loop and one
// c-note: per iteration while x > 0 (the C body is empty).
fn logic(a: ptr i32, var b: i32) -> i32 {
    unsafe {
        if ((*a & 123) != 0) {
            b = 1;
        }
        if ((*a & ~222) != 0) {
            b = 2;
        }
        if ((124 & *a) != 0) {
            b = 3;
        }
        if ((~111 & *a) != 0) {
            b = 4;
        }
        if ((~*a & 23) != 0) {
            b = 1;
        }
        if ((~*a & ~22) != 0) {
            b = 2;
        }
        if ((24 & ~*a) != 0) {
            b = 3;
        }
        if ((~11 & ~*a) != 0) {
            b = 4;
        }
        if ((~*a & b) != 0) {
            b = 1;
        }
        if ((~*a & ~b) != 0) {
            b = 2;
        }
        if ((*a & ~*a) != 0) {
            b = 3;
        }
    }
    return b;
}
fn x(var a: i32, var b: i32, var c: i32) -> i32 {
    a = 0;
    a -= 1;
    while (a > 0) {
        a -= 1;
    }
    b = -1;
    b -= 1;
    while (b > 0) {
        b -= 1;
    }
    c = -65536;
    c -= 1;
    while (c > 0) {
        c -= 1;
    }
    return a + b + c;
}
