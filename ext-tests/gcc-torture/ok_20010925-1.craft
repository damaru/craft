// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010925-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ maps to usize; memcpy is a hand-written extern; array
// c-note: arguments are passed as element pointers inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
var src: [10]i32 = [0, ..];
var dst: [10]i32 = [0, ..];

fn foo(a: ptr void, b: ptr void, c: c_uint) -> i32 {
    if c == (0 as c_uint) {
        return 1;
    }
    unsafe {
        memcpy(a, b as ptr const void, c as usize);
    }
    return 0;
}

fn main() -> i32 {
    unsafe {
        if foo((&dst[0]) as ptr void, (&src[0]) as ptr void, 10 as c_uint) != 0 {
            abort();
        }
    }
    exit(0);
    return 0;
}
