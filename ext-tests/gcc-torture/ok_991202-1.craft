// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991202-1.c
// tags: portable c89 needs-libc
// c-note: file-scope globals x/y become main locals; do-while becomes
// c-note: while (true) with a break on the exit condition.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: i32 = 2;
    var y: i32 = x;
    while (true) {
        x = y;
        y = 2 * y;
        if ((y - x) >= 20) {
            break;
        }
    }
    exit(0);
    return 0;
}
