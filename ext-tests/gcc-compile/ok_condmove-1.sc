// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/condmove-1.c
// tags: portable c89
// c-note: long long becomes c_longlong; a == b compares in c_longlong
// c-note: and the bool result is stored as i32 0/1.
fn f1(a: c_longlong) -> i32 {
    var b: i32 = 822920;
    var t: i32 = 0;
    if (a == (b as c_longlong)) {
        t = 1;
    }
    return t * b;
}
