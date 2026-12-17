// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/970214-1.c
// tags: portable c99 needs-libc
// c-note: L'1' wide character literals have no SafeC spelling; the
// c-note: compared wide values (both the same character) become
// c-note: equal c_int values from the ordinary char literal, and
// c-note: the exit status is sequenced explicitly.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var w1: c_int = '1' as c_int;
    var w2: c_int = '1' as c_int;
    if (w1 != w2) {
        exit(1);
    }
    exit(0);
    return 0;
}
