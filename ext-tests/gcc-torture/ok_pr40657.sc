// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40657.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty asm volatile in bar is dropped (no effect on
// c-note: the value); __attribute__((noinline)) is dropped. The
// c-note: long long global value is composed through a u64 const
// c-note: (E313) and never written, so it is a const global.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const vv: u64 = 0x123456789abc;
const v_g: c_longlong = vv as c_longlong;
fn bar(x: ptr i32) -> void {
}
fn foo() -> c_longlong {
    var x: i32 = 0;
    bar((&x) as ptr i32);
    return v_g;
}
fn main() -> i32 {
    if (foo() != v_g) {
        abort();
    }
    exit(0);
    return 0;
}
