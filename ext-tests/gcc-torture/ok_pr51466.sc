// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51466.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped
// c-note: and volatile on the local arrays is dropped (no SafeC
// c-note: volatile spelling); pointer dereferences are inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32) -> i32 {
    var v: [4]i32 = [0, ..];
    var p: ptr i32 = null;
    v[i as usize] = 6;
    p = (&v[i as usize]) as ptr i32;
    unsafe {
        return *p;
    }
}
fn bar_fn(i: i32) -> i32 {
    var v: [4]i32 = [0, ..];
    var p: ptr i32 = null;
    v[i as usize] = 6;
    p = (&v[i as usize]) as ptr i32;
    unsafe {
        *p = 8;
    }
    return v[i as usize];
}
fn baz(i: i32) -> i32 {
    var v: [4]i32 = [0, ..];
    var p: ptr i32 = null;
    v[i as usize] = 6;
    p = (&v[0]) as ptr i32;
    unsafe {
        *p = 8;
    }
    return v[i as usize];
}
fn main() -> i32 {
    if (foo(3) != 6 || bar_fn(2) != 8 || baz(0) != 8 || baz(1) != 6) {
        abort();
    }
    return 0;
}
