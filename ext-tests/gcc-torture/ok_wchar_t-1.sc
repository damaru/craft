// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/wchar_t-1.c
// tags: portable c99 needs-libc
// c-note: wide literals have no SafeC spelling; wchar_t becomes c_int.
// c-note: L"\u00c4" is the 2-element array [196, 0] (U+00C4) and the
// c-note: sizeof(x)/sizeof(wchar_t) == 2 check becomes an explicit
// c-note: element comparison (sizeof itself is not lowered).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const xarr: [2]c_int = [196, 0];
fn main() -> i32 {
    var y: c_int = 196;
    if (xarr[0] != 196 || xarr[1] != 0) {
        abort();
    }
    if (y != 196) {
        abort();
    }
    exit(0);
    return 0;
}
