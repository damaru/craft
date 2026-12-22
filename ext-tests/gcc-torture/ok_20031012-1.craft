// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031012-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: STACK_SIZE is undefined here, so ARRAY_SIZE/STRLEN take the
// c-note: 15000/13371 values; __builtin_strlen becomes cs.strlen from
// c-note: string.h. main's unused argc/argv are dropped (plain main).
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
const ARRAY_SIZE: usize = 15000;
fn foo() -> void {
    var a: [ARRAY_SIZE]c_char = [0 as c_char, ..];
    unsafe {
        a[0] = 0 as c_char;
        cs.memset((&a[0]) as ptr void, 205, 13371 as usize);
        a[13371] = 0 as c_char;
        if (cs.strlen((&a[0]) as ptr const c_char) != (13371 as usize)) {
            abort();
        }
    }
}
fn main() -> i32 {
    foo();
    return 0;
}
