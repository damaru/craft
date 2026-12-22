// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr122000.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the #if is resolved for LP64 (8-byte long long, 8-bit char, sync
// c-note: compare-and-swap available); aligned(8) becomes pragma(align(8))
// c-note: on the type alias; the single-threaded __sync_add_and_fetch is
// c-note: rewritten as a plain add-and-fetch in unsafe; the large constants
// c-note: are u64 locals cast to c_ulonglong.
extern "C" {
    fn abort() -> void;
}
pragma(align(8))
type ull8 = c_ulonglong;
var ll: ull8 = 0;
const cg: c_char = 1;
fn main() -> i32 {
    var addv: u64 = 0xfedcba9876543210;
    var chunk: c_ulonglong = addv as c_ulonglong;
    chunk = chunk + (cg as c_ulonglong);
    var xv: c_ulonglong = 0;
    unsafe {
        ll = ll + chunk;
        xv = ll;
    }
    var ev: u64 = 0xfedcba9876543211;
    if (xv != (ev as c_ulonglong)) {
        abort();
    }
    return 0;
}
