// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050106-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static inline is dropped; the *p read cast to c_ushort and
// c-note: taking the address of the global u are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var u: c_uint = 0;
fn foo(p: ptr c_uint) -> c_ushort {
    unsafe {
        return (*p) as c_ushort;
    }
}
fn main() -> i32 {
    var r: c_ushort = 0 as c_ushort;
    unsafe {
        r = foo((&u) as ptr c_uint);
        if ((r & (0x8000 as c_ushort)) != (0 as c_ushort)) {
            abort();
        }
    }
    return 0;
}
