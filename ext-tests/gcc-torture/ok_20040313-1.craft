// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040313-1.c
// tags: portable c89 needs-libc
// c-note: t[d]++ used as a value is sequenced: save t[d], increment
// c-note: t[d], then assign the saved value to d.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var t: [1025]i32 = [1024, ..];
    var d: i32 = 0;
    var dv: i32 = t[d];
    t[d] += 1;
    d = dv;
    if (t[0] != 1025) {
        abort();
    }
    if (d != 1024) {
        abort();
    }
    return 0;
}
