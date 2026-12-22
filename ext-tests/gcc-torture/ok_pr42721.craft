// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42721.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static int a/b become var globals a_g/b_g; the short-
// c-note: circuit expression b ^= c && (...) is sequenced
// c-note: explicitly (foo is still called before the && test, as
// c-note: in C the left operand c is evaluated first and foo is in
// c-note: the right operand, so it runs). -1ULL is (0 - 1) as
// c-note: c_ulonglong; the 1L comparison is in c_ulonglong.
// c-note: Global read/write is in unsafe.
extern "C" {
    fn abort() -> void;
}
var a_g: i32 = 0;
var b_g: i32 = 0;
fn foo(x: c_ulonglong, y: c_ulonglong) -> c_ulonglong {
    return x / y;
}
fn main() -> i32 {
    var c: c_ulonglong = 1;
    var av: i32 = 0;
    unsafe {
        av = a_g;
    }
    const neg1: c_ulonglong = (0 - 1) as c_ulonglong;
    var fr: c_ulonglong = foo(av as c_ulonglong, neg1);
    var ne: i32 = ((fr != (1 as c_ulonglong)) as i32);
    var rhs: i32 = 0;
    if (c != (0 as c_ulonglong)) {
        rhs = ne;
    }
    unsafe {
        b_g = b_g ^ rhs;
    }
    var bv: i32 = 0;
    unsafe {
        bv = b_g;
    }
    if (bv != 1) {
        abort();
    }
    return 0;
}
