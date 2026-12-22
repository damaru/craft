// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/iftrap-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_trap and __builtin_abort both become the libc
// c-note: abort (declared extern "C"; the void prototypes bar/baz
// c-note: likewise). The while (1) loops are kept as while (true).

extern "C" {
    fn bar() -> void;
    fn baz() -> void;
    fn abort() -> void;
}
fn f1(p: i32) -> void {
    if (p != 0) {
        abort();
    }
}
fn f2(p: i32) -> void {
    if (p != 0) {
        abort();
    } else {
        bar();
    }
}
fn f3(p: i32) -> void {
    if (p != 0) {
        bar();
    } else {
        abort();
    }
}
fn f4(p: i32, q: i32) -> void {
    if (p != 0) {
        bar();
        if (q != 0) {
            bar();
        }
    } else {
        abort();
    }
}
fn f5(p: i32) -> void {
    if (p != 0) {
        abort();
    } else {
        abort();
    }
}
fn f6(p: i32) -> void {
    if (p != 0) {
        abort();
    } else {
        abort();
    }
}
fn f7(p: i32) -> void {
    if (p != 0) {
        abort();
    } else {
        abort();
    }
}
fn f8(p: i32) -> void {
    if (p != 0) {
        abort();
    } else {
        bar();
        abort();
    }
}
fn f9(p: i32) -> void {
    if (p != 0) {
        bar();
        abort();
    } else {
        abort();
    }
}
fn f10(p: i32) -> void {
    if (p != 0) {
        abort();
    }
    while (true) {
        bar();
    }
}
fn f11(p: i32) -> void {
    if (p != 0) {
        abort();
    } else {
        bar();
    }
    while (true) {
        baz();
    }
}
