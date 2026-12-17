// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000225-1.c
// tags: portable c89 needs-libc
// c-note: nResult is initialized to 0; the do-while becomes while(true)
// c-note: with the i < 0 test at the bottom.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var nResult: i32 = 0;
    var b: i32 = 0;
    var i: i32 = -1;
    while (true) {
        if (b != 0) {
            abort();
            nResult = 1;
        } else {
            nResult = 0;
        }
        i += 1;
        b = (i + 2) * 4;
        if (!(i < 0)) {
            break;
        }
    }
    exit(0);
    return 0;
}
