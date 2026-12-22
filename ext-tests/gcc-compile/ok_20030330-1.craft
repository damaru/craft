// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030330-1.c
// tags: portable c89
// c-note: 0x3fffffffffffffff is composed as 2^62 - 1 (65536^2 *
// c-note: 1073741824 - 1) because the literal trips E313.
fn f(x: c_ulong) -> c_ulong {
    var p: c_ulong = 65536;
    p = p * p;
    var q: c_ulong = 1073741824;
    p = p * q;
    var m: c_ulong = p - 1;
    return x % m;
}
