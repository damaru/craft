// source: refs/c-testsuite/tests/single-exec/00134.c
// tags: portable c99
// review: ok
// c-note: SafeC has no integer suffixes and a bare literal takes its type
// from context, so the suffixes are dropped; (1ll << 32) - 1 is built from
// c_longlong values ll and sh; -1u is 0 - 1 in c_uint held in negu; the
// conversions and the comparison results are cast with as
fn main() -> i32 {
    var i: c_long = 0;
    var u: c_ulong = 0;
    var ll: c_longlong = 1;
    var sh: c_longlong = ll << 32;
    var negu: c_uint = 0 - 1;
    i = 1;
    i = -1;
    i = -1;
    i = negu as c_long;
    i = -1;
    i = ((sh - 1) & 3) as c_long;
    i = ((sh - 1) as c_long < 0) as c_long;
    i = (negu < 0) as c_long;
    u = 1;
    u = 0 - 1;
    u = 0 - 1;
    u = 0 - 1;
    u = 0 - 1;
    u = ((sh - 1) & 3) as c_ulong;
    u = ((sh - 1) as c_long < 0) as c_ulong;
    u = (negu < 0) as c_ulong;
    return 0;
}