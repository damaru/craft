// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070212-1.c
// tags: portable c89 needs-libc
// c-note: struct f is renamed FStruct because SafeC shares one namespace
// c-note: for type and value names and main declares a variable f; the
// c-note: address-of-field picks and the *p store are inside unsafe; p
// c-note: is a var parameter because it is dereferenced as an lvalue.
struct FStruct {
    i: i32,
}
extern "C" {
    fn abort() -> void;
}
fn g(i: i32, c: i32, ff: ptr FStruct, var p: ptr i32) -> i32 {
    var t: ptr i32 = null;
    unsafe {
        if (c != 0) {
            t = (&i) as ptr i32;
        } else {
            t = (&((*ff).i)) as ptr i32;
        }
        *p = 0;
        return *t;
    }
}
fn main() -> i32 {
    var f: FStruct = FStruct { i: 1 };
    if (g(5, 0, (&f) as ptr FStruct, (&f.i) as ptr i32) != 0) {
        abort();
    }
    return 0;
}
