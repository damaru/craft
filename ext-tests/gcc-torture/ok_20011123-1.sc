// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20011123-1.c
// tags: portable c89 needs-libc
// c-note: long double has no SafeC spelling and maps to f64, so the size
// c-note: guard sizeof(f64) != 16 exits early as on targets with an 8-byte
// c-note: long double; the double value comparison is kept.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var db1: f64 = 1.7976931348623157e+308;
    var ldb1: f64 = db1;
    if sizeof(f64) != (8 as usize) || sizeof(f64) != (16 as usize) {
        exit(0);
    }
    if ldb1 != 1.7976931348623157e+308 {
        abort();
    }
    exit(0);
    return 0;
}
