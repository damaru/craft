// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59014.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the (b > 0) | (a & 1) test converts the comparison to
// c-note: an i32 0/1 before the bitwise or. The C for(;;c++)
// c-note: is a while(true) with c += 1. __builtin_abort is abort.
// c-note: var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 2;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn foo() -> i32 {
    unsafe {
        while (true) {
            var gt: i32 = if (b > 0) { 1 } else { 0 };
            var bw: i32 = gt | (a & 1);
            if (bw == 0) {
                d = a;
                return 0;
            }
            c += 1;
        }
    }
}
fn main() -> i32 {
    foo();
    unsafe {
        if (d != 2) {
            abort();
        }
        return 0;
    }
}
