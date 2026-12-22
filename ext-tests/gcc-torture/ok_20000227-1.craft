// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000227-1.c
// tags: portable c89 needs-libc
// c-note: both string initializers spell the same three raw bytes 0x00,
// c-note: 0xff, 0x00 (g's literal contains a raw 0xff byte); the C
// c-note: sizeof(f)/sizeof(g) checks become sizeof([3]c_uchar).
const f: [3]c_uchar = [0, 255, 0];
const g: [3]c_uchar = [0, 255, 0];
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    if (sizeof([3]c_uchar) != 3 || sizeof([3]c_uchar) != 3) {
        abort();
    }
    if (f[0] != g[0]) {
        abort();
    }
    if (f[1] != g[1]) {
        abort();
    }
    if (f[2] != g[2]) {
        abort();
    }
    return 0;
}
