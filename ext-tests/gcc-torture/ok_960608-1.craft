// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960608-1.c
// tags: portable c89 needs-libc
// c-note: The bit-fields (widths 2,3,1,1,1 in one byte) are used
// c-note: only as integer fields, never through sizeof or byte
// c-note: reads, so they become plain c_uchar fields with masks
// c-note: matching the widths applied on assignment. Field access
// c-note: through the pointer parameter is inside unsafe.
struct a_struct { a: c_uchar, b: c_uchar, c: c_uchar, d: c_uchar, e: c_uchar }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(flags: ptr a_struct) -> i32 {
    unsafe {
        if ((*flags).c != (0 as c_uchar) || (*flags).d != (1 as c_uchar) || (*flags).e != (1 as c_uchar) || (*flags).a != (2 as c_uchar) || (*flags).b != (3 as c_uchar)) {
            return 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    var flags: a_struct = a_struct { a: 0, b: 0, c: 0, d: 0, e: 0 };
    flags.c = (0 as c_uchar) & (1 as c_uchar);
    flags.d = (1 as c_uchar) & (1 as c_uchar);
    flags.e = (1 as c_uchar) & (1 as c_uchar);
    flags.a = (2 as c_uchar) & (3 as c_uchar);
    flags.b = (3 as c_uchar) & (7 as c_uchar);
    if (foo((&flags) as ptr a_struct) != 0) {
        abort();
    } else {
        exit(0);
    }
    return 0;
}
