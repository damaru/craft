// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000205-1.c
// tags: portable c89 needs-libc
// c-note: do-while rewritten as while(true) with the condition at the
// c-note: bottom; (a & 128) and f(0) are used as predicates.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: i32) -> i32 {
    if (a == 0) {
        return 0;
    }
    while (true) {
        if ((a & 128) != 0) {
            return 1;
        }
        if (f(0) == 0) {
            break;
        }
    }
    return 0;
}
fn main() -> i32 {
    if (f(~128) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
