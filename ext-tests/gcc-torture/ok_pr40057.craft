// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40057.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. The 0x1682a9aaa /
// c-note: 0x1882a9aaa constants exceed the i32 range checked for
// c_* literal contexts (E313), so they are composed through u64
// c-note: locals and cast. sizeof(c_longlong) type-checks against
// c-note: 8 as usize and is kept (no xfail: check passes).
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ulonglong) -> i32 {
    var y: c_ulonglong = (x >> (31 as c_ulonglong)) & (1 as c_ulonglong);
    if (y == (0 as c_ulonglong)) {
        return 0;
    }
    return 0 - 1;
}
fn bar(x: c_longlong) -> i32 {
    var y: c_longlong = (x >> (31 as c_longlong)) & (1 as c_longlong);
    if (y == (0 as c_longlong)) {
        return 0;
    }
    return 0 - 1;
}
fn main() -> i32 {
    const v1: u64 = 0x1682a9aaa;
    const v2: u64 = 0x1882a9aaa;
    if (sizeof(c_longlong) != (8 as usize)) {
        return 0;
    }
    if (foo(v1 as c_ulonglong) != 0) {
        abort();
    }
    if (foo(v2 as c_ulonglong) == 0) {
        abort();
    }
    if (bar(v1 as c_longlong) != 0) {
        abort();
    }
    if (bar(v2 as c_longlong) == 0) {
        abort();
    }
    return 0;
}
