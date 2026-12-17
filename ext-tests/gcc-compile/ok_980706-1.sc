// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980706-1.c
// tags: portable c89
// c-note: the bodiless g prototype becomes an extern declaration. The
// c-note: logical && result is returned as 1 or 0.
extern "C" {
    fn g(v: c_longlong) -> void;
}
fn f(v1: c_longlong, v2: c_longlong, v3: c_longlong, v4: c_longlong) -> c_longlong {
    g(v1);
    g(v2);
    g(v3);
    g(v4);
    var r: bool = (v1 != 0) && (v2 != 0);
    if (r) {
        return 1;
    }
    return 0;
}
