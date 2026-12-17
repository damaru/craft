// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001112-1.c
// tags: portable c99 needs-libc
// c-note: long long arithmetic literals are cast to c_longlong explicitly.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    var i: c_longlong = 1;
    i = i * (2 as c_longlong) + (1 as c_longlong);
    if (i != (3 as c_longlong)) {
        abort();
    }
    exit(0);
    return 0;
}
