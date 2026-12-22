// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/930529-1.c
// tags: portable c89 needs-libc
// c-note: The anonymous union is named u_union. Union field access is inside
// c-note: unsafe, and byte comparisons use explicit c_uchar casts. The
// c-note: __arm__/__thumb__ byte order alternative is dropped (not this
// c-note: target); sizeof(char) / sizeof(double) keep their type forms.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union u_union { d: f64, c: [8]c_uchar }
fn main() -> i32 {
    var d: u_union = u_union { d: 0.0 };
    unsafe {
        d.d = 1.0 / 7.0;
        if (sizeof(c_char) * 8 == sizeof(f64)) {
            if (d.c[0] == (0x92 as c_uchar) && d.c[1] == (0x24 as c_uchar) && d.c[2] == (0x49 as c_uchar) && d.c[3] == (0x92 as c_uchar) && d.c[4] == (0x24 as c_uchar) && d.c[5] == (0x49 as c_uchar) && d.c[6] == (0xc2 as c_uchar) && d.c[7] == (0x3f as c_uchar)) {
                exit(0);
            }
            if (d.c[7] == (0x92 as c_uchar) && d.c[6] == (0x24 as c_uchar) && d.c[5] == (0x49 as c_uchar) && d.c[4] == (0x92 as c_uchar) && d.c[3] == (0x24 as c_uchar) && d.c[2] == (0x49 as c_uchar) && d.c[1] == (0xc2 as c_uchar) && d.c[0] == (0x3f as c_uchar)) {
                exit(0);
            }
            abort();
        }
    }
    exit(0);
    return 0;
}
