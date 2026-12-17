// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920929-1.c
// tags: portable c99 needs-libc
// c-note: The C99 VLA double v[n] is spelled as a concrete [100]f64
// c-note: array, the only size the test calls f with.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(n: i32) -> void {
    var v: [100]f64 = [0.0, ..];
    var i: i32 = 0;
    while (i < n) {
        v[i] = 0.0;
        i += 1;
    }
}
fn main() -> i32 {
    f(100);
    exit(0);
    return 0;
}
