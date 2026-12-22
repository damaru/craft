// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20140212-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline,noclone)) dropped and __builtin_abort
// c-note: becomes abort(); 0xffffffff is built as (0 as c_uint) - 1.
extern "C" {
    fn abort() -> void;
}
fn f(usvlanid: c_ushort) -> i32 {
    var uivlanid: c_uint = (0 as c_uint) - (1 as c_uint);
    if ((0xffff as c_ushort) != usvlanid) {
        uivlanid = usvlanid as c_uint;
    }
    return uivlanid as i32;
}
fn main() -> i32 {
    if (f(1) != 1) {
        abort();
    }
    if (f(0xffff) != -1) {
        abort();
    }
    return 0;
}
