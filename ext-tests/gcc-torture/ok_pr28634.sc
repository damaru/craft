// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr28634.c
// tags: portable c89 needs-libc
// c-note: the hex float -0x1.0p53 is folded to the decimal literal
// c-note: -9007199254740992.0 (exactly -2^53). The var globals x/y
// c-note: are read and written in main inside an unsafe block.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var x: f64 = -9007199254740992.0;
var y: f64 = 1.0;
fn main() -> i32 {
    unsafe {
        while (y > 0.0) {
            y += x;
        }
        if (y != x + 1.0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
