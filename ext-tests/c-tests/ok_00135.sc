// source: refs/c-testsuite/tests/single-exec/00135.c
// tags: portable c99
// review: ok
// c-note: SafeC has no integer suffixes and a bare literal takes its type
// from context, so the suffixes are dropped; -1u is 0 - 1 in c_uint held
// in negu; -1ll & 3 is -1 & 3 on c_longlong, which wraps as in C; the
// unsigned 0 - 1 is 2^64 - 1; the comparison results are cast with as
fn main() -> i32 {
    var i: c_longlong = 0;
    var u: c_ulonglong = 0;
    var negu: c_uint = 0 - 1;
    i = 1;
    i = -1;
    i = -1;
    i = negu as c_longlong;
    i = -1;
    i = -1 & 3;
    i = (-1 < 0) as c_longlong;
    u = 1;
    u = 0 - 1;
    u = 0 - 1;
    u = 0 - 1;
    u = 0 - 1;
    u = (0 - 1) & 3;
    u = ((0 - 1) < 0) as c_ulonglong;
    return 0;
}