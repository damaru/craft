// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr71335.c
// tags: portable c89 needs-libc
// c-note: exit is declared in extern "C"; a trailing return 0
// c-note: follows it for the checker.
extern "C" {
    fn exit(status: c_int) -> void;
}
var a: i32 = 0;
var b: i32 = 0;
fn main() -> i32 {
    unsafe {
        while (a < 0 || b != 0) {
            b = 0;
            while (b < 9) {
                b += 1;
            }
        }
        exit(0);
        return 0;
    }
}
