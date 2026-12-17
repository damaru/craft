// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vrp-1.c
// tags: portable c89 needs-libc
// c-note: f assigns to its parameter, so it is declared var; main
// c-note: takes no arguments in SafeC (argc/argv were unused).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(var a: i32) -> i32 {
    if (a != 2) {
        a = -a;
        if (a == 2) {
            return 0;
        }
        return 1;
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
