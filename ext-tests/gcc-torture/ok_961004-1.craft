// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961004-1.c
// tags: portable c89 needs-libc
// c-note: j is uninitialised in C but assigned on the first pass
// c-note: before any read; it becomes 0. Reading and incrementing
// c-note: the k global is inside unsafe.
var k: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var j: i32 = 0;
    for (var i: i32 = 0; i < 2; i += 1) {
        var kv: i32 = 0;
        unsafe {
            kv = k;
        }
        if (kv != 0) {
            if (j != 2) {
                abort();
            }
        } else {
            j = 2;
            unsafe {
                k += 1;
            }
        }
    }
    exit(0);
    return 0;
}
