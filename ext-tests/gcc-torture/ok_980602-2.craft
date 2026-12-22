// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980602-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if __INT_MAX__ < 2147483647 is resolved by hand: __INT_MAX__
// c-note: is 2147483647, so the #else branch is kept. The 30-bit field
// c-note: bit is used only as integer packing (no layout or sizeof is
// c-note: tested), so it becomes a plain c_uint field; t.bit++ is
// c-note: sequenced as old value then increment. Global t is in unsafe.
struct T { bit: c_uint }
var t: T = T { bit: 0 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var old: c_uint = 0;
    unsafe {
        old = t.bit;
        t.bit = t.bit + 1;
        if (old == 0) {
            exit(0);
        } else {
            abort();
        }
    }
    return 0;
}
