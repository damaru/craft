// source: refs/c-testsuite/tests/single-exec/00133.c
// tags: portable c99
// review: ok
// c-note: SafeC has no integer suffixes and a bare literal takes its type
// from context, so the suffixes are dropped; -1u is 0 - 1 in c_uint
// (4294967295, wrapping as in C) held in negu; the conversions between
// the assigned type and negu are written as as; the comparison results
// are cast with as
fn main() -> i32 {
    var i: i32 = 0;
    var u: c_uint = 0;
    var negu: c_uint = 0 - 1;
    i = 1;
    i = -1;
    i = -1;
    i = negu as i32;
    i = -1;
    i = (32766 + 1) & 3;
    i = (32768 < 0) as i32;
    i = (negu < 0) as i32;
    u = 1;
    u = 0 - 1;
    u = 0 - 1;
    u = 0 - 1;
    u = 0 - 1;
    u = (32768 < 0) as c_uint;
    u = (32766 + 1) & 3;
    u = (negu < 0) as c_uint;
    return 0;
}