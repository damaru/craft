// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/memtst.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the dg stack_size option is dropped; the #ifdef resolves
// c-note: to SIZE 65536. __builtin_bzero is rewritten as libc
// c-note: memset via cinclude string.h. The do-while(--a) is
// c-note: rewritten as a while (true) loop with an explicit
// c-note: decrement and break test, so a is a var parameter.
// c-note: main falls off the end in C; return 0 is added.
use st = cinclude("string.h");
const SIZE: i32 = 65536;
fn memtst(p: ptr i32, var a: i32) -> void {
    while (true) {
        var v: i32 = 0;
        unsafe {
            v = p[a as usize];
        }
        if (v == 1) {
            break;
        }
        a -= 1;
        if (a == 0) {
            break;
        }
    }
}
fn main() -> i32 {
    var a: [SIZE]i32 = [0, ..];
    st.memset((&a[0]) as ptr void, 0, 262144 as usize);
    for (var i: i32 = 0; i < 100; i += 1) {
        memtst((&a[0]) as ptr i32, SIZE);
    }
    return 0;
}
