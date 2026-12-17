// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070424-1.c
// tags: portable c89 needs-libc
// c-note: the goto doit is rewritten with a bool flag: falling through
// c-note: do_exit/do_abort is kept in order and the label body runs only
// c-note: when the flag is set.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn do_exit() -> void {
    exit(0);
}
fn do_abort() -> void {
    abort();
}
fn foo(x: i32, a: i32) -> void {
    var doit: bool = false;
    if (x < a) {
        doit = true;
    }
    if (!doit) {
        do_exit();
        if (x != a) {
            doit = true;
        }
    }
    if (!doit) {
        do_abort();
        return;
    }
    do_abort();
}
fn main() -> i32 {
    foo(1, 0);
    return 0;
}
