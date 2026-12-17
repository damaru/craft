// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38819.c
// tags: portable c89 needs-libc
// c-note: volatile on the globals is dropped; global reads/writes
// c-note: are in unsafe. foo is noinline and exits; the loop body
// c-note: after the foo call (including the si1 % si2 with si2 == 0)
// c-note: is unreachable in C and kept only for form.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a_g: i32 = 1;
var b_g: i32 = 0;
var x_g: i32 = 2;
var r_g: i32 = 8;
fn foo() -> void {
    exit(0);
}
fn main() -> i32 {
    var si1: i32 = 0;
    var si2: i32 = 0;
    unsafe {
        si1 = a_g;
        si2 = b_g;
    }
    for (var i: i32 = 0; i < 100; i += 1) {
        foo();
        var xv: i32 = 0;
        unsafe {
            xv = x_g;
        }
        if (xv == 8) {
            i += 1;
        }
        unsafe {
            r_g += i + si1 % si2;
        }
    }
    abort();
    return 0;
}
