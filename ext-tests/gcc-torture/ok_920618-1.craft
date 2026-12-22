// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920618-1.c
// tags: portable c89 needs-libc
// c-note: The float literal is stored in an f32 local and promoted to
// c-note: f64 for the comparison, as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var f: f32 = 1.17549435e-38;
    if ((f as f64) <= 1.1) { exit(0); }
    abort();
    return 0;
}
