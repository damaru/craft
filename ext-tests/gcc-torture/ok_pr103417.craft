// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr103417.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 8/24-bit signed bit-fields a/b are rewritten as
// c-note: plain i32 fields (only the values 0 and 1 are stored,
// c-note: which fit both widths, so the truncation is not
// c-note: observable); the anonymous struct becomes BF417 and
// c-note: the global c becomes c_g, read in unsafe.
struct BF417 {
    a: i32,
    b: i32
}
var c_g: BF417 = BF417 { a: 0, b: 1 };
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var bv: i32 = 0;
    unsafe {
        bv = c_g.b;
    }
    if ((bv != 0) && (bv == 0)) {
        abort();
    }
    return 0;
}
