// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930111-1.c
// tags: portable c89 needs-libc
// c-note: wwrite is defined before main (no forward declarations);
// c-note: the -fpermissive harness flag has no SafeC equivalent.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn wwrite(i: c_longlong) -> i32 {
    match (i) {
        3 | 10 | 23 | 28 | 47 => { return 0; }
        default => { return 123; }
    }
}
fn main() -> i32 {
    if (wwrite(0 as c_longlong) != 123) {
        abort();
    }
    exit(0);
    return 0;
}
