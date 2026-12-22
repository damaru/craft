// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030128-1.c
// tags: portable c89 needs-libc
// c-note: volatile is dropped; x /= y is written with C integer promotions
// c-note: (int 50 / int -5 = -10) and cast to c_uchar; global accesses are
// c-note: inside unsafe.
var x: c_uchar = 50;
const y: c_short = -5;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        x = ((x as i32) / (y as i32)) as c_uchar;
        if (x != ((-10) as c_uchar)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
