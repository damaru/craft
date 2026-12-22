// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/compare-1.c
// tags: portable c89 needs-libc
// c-note: the int functions have no return on the fall-through path in C;
// c-note: a return 0 is added. !ok is written ok == 0.
extern "C" {
    fn abort() -> void;
}
fn ieq(x: i32, y: i32, ok: i32) -> i32 {
    if ((x <= y) && (x >= y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    if ((x <= y) && (x == y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    if ((x <= y) && (y <= x)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    if ((y == x) && (x <= y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    return 0;
}
fn ine(x: i32, y: i32, ok: i32) -> i32 {
    if ((x < y) || (x > y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    return 0;
}
fn ilt(x: i32, y: i32, ok: i32) -> i32 {
    if ((x < y) && (x != y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    return 0;
}
fn ile(x: i32, y: i32, ok: i32) -> i32 {
    if ((x < y) || (x == y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    return 0;
}
fn igt(x: i32, y: i32, ok: i32) -> i32 {
    if ((x > y) && (x != y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    return 0;
}
fn ige(x: i32, y: i32, ok: i32) -> i32 {
    if ((x > y) || (x == y)) {
        if (ok == 0) { abort(); }
    } else {
        if (ok != 0) { abort(); }
    }
    return 0;
}
fn main() -> i32 {
    ieq(1, 4, 0);
    ieq(3, 3, 1);
    ieq(5, 2, 0);
    ine(1, 4, 1);
    ine(3, 3, 0);
    ine(5, 2, 1);
    ilt(1, 4, 1);
    ilt(3, 3, 0);
    ilt(5, 2, 0);
    ile(1, 4, 1);
    ile(3, 3, 1);
    ile(5, 2, 0);
    igt(1, 4, 0);
    igt(3, 3, 0);
    igt(5, 2, 1);
    ige(1, 4, 0);
    ige(3, 3, 1);
    ige(5, 2, 1);
    return 0;
}
