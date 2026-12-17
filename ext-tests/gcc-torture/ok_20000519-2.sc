// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000519-2.c
// tags: portable c89 needs-libc
// c-note: global x is never written and becomes const c_long; b is the
// c-note: i32 0/1 result of the x != -1 comparison cast with as i32.
const x: c_long = -1;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var b: i32 = (x != -1) as i32;
    if (b != 0) {
        abort();
    }
    exit(0);
    return 0;
}
