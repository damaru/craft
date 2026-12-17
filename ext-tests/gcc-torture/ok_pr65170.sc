// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65170.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the __SIZEOF_INT128__ typedef branch is resolved to
// c-note: c_ulonglong for V and H (no __int128 type; the concrete
// c-note: values 1,1 and the all-ones mask behave the same); the
// c-note: mask (H)-1 is (0 as c_ulonglong) - 1; parameters are var
// c-note: because C assigns to them; attributes dropped; abort.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(var b: c_ulonglong, var c: c_ulonglong) -> void {
    var mask: c_ulonglong = (0 as c_ulonglong) - (1 as c_ulonglong);
    b = b & mask;
    c = c & mask;
    var av: c_ulonglong = b * c;
    if (av != (1 as c_ulonglong)) {
        abort();
    }
}
fn main() -> i32 {
    foo_fn(1 as c_ulonglong, 1 as c_ulonglong);
    return 0;
}
