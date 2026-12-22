// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr89826.c
// tags: portable c89 needs-libc
// c-note: typedefs u32/u64 resolve to c_uint/c_ulonglong; the
// c-note: ternary a -= d ? 0 : ~a and global reads are sequenced
// c-note: inside unsafe with locals copied out.
extern "C" {
    fn abort() -> void;
}
var ga: c_ulonglong = 0 as c_ulonglong;
var gb: c_uint = 0 as c_uint;
fn foo(d: c_uint) -> c_ulonglong {
    var av: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        av = ga;
        var sub: c_ulonglong = if (d != (0 as c_uint)) { 0 as c_ulonglong } else { ~av };
        av = av - sub;
        ga = av;
    }
    var bv: c_uint = 0 as c_uint;
    unsafe {
        bv = gb;
    }
    return av + (bv as c_ulonglong);
}
fn main() -> i32 {
    if (foo(2 as c_uint) != (0 as c_ulonglong)) {
        abort();
    }
    return 0;
}
