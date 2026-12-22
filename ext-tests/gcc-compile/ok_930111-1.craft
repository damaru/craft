// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930111-1.c
// tags: portable c89 needs-libc
// c-note: strcmp comes from cinclude string.h; vfork is given an
// c-note: extern C declaration returning c_int. The K&R char *
// c-note: parameter is typed and f (implicit int) returns d.
use strh = cinclude("string.h");
extern "C" {
    fn vfork() -> c_int;
}
fn f(a: ptr c_char) -> i32 {
    var d: i32 = strh.strcmp(a, "-") as i32;
    while (vfork() < 0) {
    }
    return d;
}
