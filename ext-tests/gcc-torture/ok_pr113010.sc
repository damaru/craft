// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr113010.c
// tags: portable c89 needs-libc
// c-note: the comma expression keeps only its second operand; the large
// c-note: constant is a u64 local cast to c_ulonglong; reading the var
// c-note: global and its conversion are in unsafe.
extern "C" {
    fn abort() -> void;
}
var minus_1: i32 = 0 - 1;
fn main() -> i32 {
    var fv: u64 = 4294967295;
    var lhs: c_ulonglong = fv as c_ulonglong;
    var mv: i32 = 0;
    unsafe {
        mv = minus_1;
    }
    var mrhs: c_ulonglong = mv as c_ulonglong;
    if (lhs >= mrhs) {
        abort();
    }
    return 0;
}
