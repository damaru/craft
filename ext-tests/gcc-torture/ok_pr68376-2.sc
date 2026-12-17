// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68376-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped on f1-f8.
extern "C" {
    fn abort() -> void;
}
fn f1(x: i32) -> i32 {
    return if (x < 0) { (~x) } else { x };
}
fn f2(x: i32) -> i32 {
    return if (x < 0) { x } else { (~x) };
}
fn f3(x: i32) -> i32 {
    return if (x <= 0) { (~x) } else { x };
}
fn f4(x: i32) -> i32 {
    return if (x <= 0) { x } else { (~x) };
}
fn f5(x: i32) -> i32 {
    return if (x >= 0) { (~x) } else { x };
}
fn f6(x: i32) -> i32 {
    return if (x >= 0) { x } else { (~x) };
}
fn f7(x: i32) -> i32 {
    return if (x > 0) { (~x) } else { x };
}
fn f8(x: i32) -> i32 {
    return if (x > 0) { x } else { (~x) };
}
fn main() -> i32 {
    if (f1(5) != 5 || f1(0 - 5) != 4 || f1(0) != 0) {
        abort();
    }
    if (f2(5) != (0 - 6) || f2(0 - 5) != (0 - 5) || f2(0) != (0 - 1)) {
        abort();
    }
    if (f3(5) != 5 || f3(0 - 5) != 4 || f3(0) != (0 - 1)) {
        abort();
    }
    if (f4(5) != (0 - 6) || f4(0 - 5) != (0 - 5) || f4(0) != 0) {
        abort();
    }
    if (f5(5) != (0 - 6) || f5(0 - 5) != (0 - 5) || f5(0) != (0 - 1)) {
        abort();
    }
    if (f6(5) != 5 || f6(0 - 5) != 4 || f6(0) != 0) {
        abort();
    }
    if (f7(5) != (0 - 6) || f7(0 - 5) != (0 - 5) || f7(0) != 0) {
        abort();
    }
    if (f8(5) != 5 || f8(0 - 5) != 4 || f8(0) != (0 - 1)) {
        abort();
    }
    return 0;
}
