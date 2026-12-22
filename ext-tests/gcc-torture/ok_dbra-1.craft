// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/dbra-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameter declarations are normalized; a is a var param
// c-note: because the body assigns to it. --a/++a used as a value are
// c-note: sequenced as an explicit decrement/increment statement first.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(var a: c_long) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        a = a - (1 as c_long);
        if (a == (0 as c_long) - (1 as c_long)) {
            return i;
        }
    }
    return -1;
}
fn f2(var a: c_long) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        a = a - (1 as c_long);
        if (a != (0 as c_long) - (1 as c_long)) {
            return i;
        }
    }
    return -1;
}
fn f3(var a: c_long) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        a = a - (1 as c_long);
        if (a == (0 as c_long)) {
            return i;
        }
    }
    return -1;
}
fn f4(var a: c_long) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        a = a - (1 as c_long);
        if (a != (0 as c_long)) {
            return i;
        }
    }
    return -1;
}
fn f5(var a: c_long) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        a = a + (1 as c_long);
        if (a == (0 as c_long)) {
            return i;
        }
    }
    return -1;
}
fn f6(var a: c_long) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        a = a + (1 as c_long);
        if (a != (0 as c_long)) {
            return i;
        }
    }
    return -1;
}
fn main() -> i32 {
    if (f1(5 as c_long) != 5) { abort(); }
    if (f2(1 as c_long) != 0) { abort(); }
    if (f2(0 as c_long) != 1) { abort(); }
    if (f3(5 as c_long) != 4) { abort(); }
    if (f4(1 as c_long) != 1) { abort(); }
    if (f4(0 as c_long) != 0) { abort(); }
    if (f5(-5 as c_long) != 4) { abort(); }
    if (f6(-1 as c_long) != 1) { abort(); }
    if (f6(0 as c_long) != 0) { abort(); }
    exit(0);
    return 0;
}
