// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vrp-3.c
// tags: portable c89 needs-libc
// c-note: f assigns to its parameter, so it is declared var; the
// c-note: ternary becomes if/else; main takes no arguments (unused).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(var a: i32) -> i32 {
    if (a < 12) {
        if (a > -15) {
            if (a > 0) {
                a = a;
            } else {
                a = -a;
            }
            if (a == 2) {
                return 0;
            }
            return 1;
        }
    }
    return 1;
}
fn main() -> i32 {
    if (f(-2) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
