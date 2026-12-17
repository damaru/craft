// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/970214-2.c
// tags: portable c99 needs-libc needs-cpp
// c-note: The m macro becomes a plain fn. L'1' wide character
// c-note: literals have no SafeC spelling; the compared wide values
// c-note: become c_int values from the ordinary char literal.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn m(L: c_int) -> c_int {
    return ('1' as c_int) + L;
}
fn main() -> i32 {
    if (m(0) != ('1' as c_int)) {
        exit(1);
    }
    exit(0);
    return 0;
}
