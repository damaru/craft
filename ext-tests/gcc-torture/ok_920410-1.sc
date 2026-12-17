// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920410-1.c
// tags: portable c89 needs-libc
// c-note: the dg-require-stack-size directive is dropped (check mode);
// c-note: implicitly declared exit becomes an extern.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var d: [40000]i32 = [0, ..];
    d[0] = 0;
    exit(0);
    return 0;
}
