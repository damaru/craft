// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950607-1.c
// tags: portable c89 needs-libc
// c-note: The anonymous struct gets the name H607; long becomes
// c_long and the mask tests are parenthesized.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct H607 { status: c_long }
fn main() -> i32 {
    var h: H607 = H607 { status: 0 };
    h.status = (0 as c_long);
    if ((h.status & (128 as c_long)) == (1 as c_long) && (h.status & (32 as c_long)) == (0 as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
