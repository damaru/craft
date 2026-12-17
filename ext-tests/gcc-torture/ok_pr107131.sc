// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr107131.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attribute is dropped; the large constant is
// c-note: a u64 local const cast to c_ulonglong (the literal
// c-note: exceeds the i32 literal range); boolean-to-integer
// c-note: conversions are explicit; -1ULL is (0 - 1).
extern "C" {
    fn abort() -> void;
}
fn foo_fn(o: c_uchar) -> c_ulonglong {
    const big_u: u64 = 10439075533421201520;
    var t1: c_ulonglong = (0 as c_ulonglong) - (((o == (0 as c_uchar)) as i32) as c_ulonglong);
    var t2: c_ulonglong = (0 as c_ulonglong) - ((t1 > (big_u as c_ulonglong)) as c_ulonglong);
    var t3: c_ulonglong = (0 as c_ulonglong) - ((t1 <= t2) as c_ulonglong);
    return t3;
}
fn main() -> i32 {
    if (foo_fn(0 as c_uchar) != ((0 as c_ulonglong) - 1)) {
        abort();
    }
    return 0;
}
