// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041212-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __noinline__ attribute is dropped; returning the function
// c-note: as ptr void and comparing with it are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> ptr void {
    unsafe {
        return (&f) as ptr void;
    }
}
fn main() -> i32 {
    unsafe {
        if (f() != ((&f) as ptr void)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
