// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960521-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: STACK_SIZE is not defined, so BLOCK_SIZE resolves to
// c-note: 32768 (const). sizeof(*a) becomes sizeof(i32). malloc
// c-note: comes from cinclude stdlib.h and its ptr void result is
// c-note: cast inside unsafe. *b++ is sequenced as a store then an
// c-note: increment, and b[-1] reads through b - 1. Global accesses
// c-note: are inside unsafe.
use libc = cinclude("stdlib.h");
const BLOCK_SIZE: usize = 32768;
var a: ptr i32 = null;
var b: ptr i32 = null;
var n: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo() -> void {
    unsafe {
        var pa: ptr i32 = a;
        var pb: ptr i32 = b;
        for (var i: i32 = 0; i < n; i += 1) {
            pa[i as usize] = -1;
        }
        for (var j: i32 = 0; j < 32767; j += 1) {
            pb[j as usize] = -1;
        }
    }
}
fn main() -> i32 {
    var prev: ptr i32 = null;
    var v: i32 = 0;
    unsafe {
        n = BLOCK_SIZE as i32;
        a = libc.malloc((n as usize) * sizeof(i32)) as ptr i32;
        b = libc.malloc((n as usize) * sizeof(i32)) as ptr i32;
        *b = 0;
        b = b + (1 as usize);
    }
    foo();
    unsafe {
        prev = b - (1 as usize);
        v = *prev;
    }
    if (v != 0) {
        abort();
    }
    exit(0);
    return 0;
}
