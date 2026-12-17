// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921019-2.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var y: f64 = 0.5;
    var x: f64 = y / 0.2;
    if (x != x) { abort(); }
    exit(0);
    return 0;
}
