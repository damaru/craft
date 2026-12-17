// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980617-1.c
// tags: portable c89 needs-libc
// c-note: *p reads and the i32-to-c_uint pointer cast for &i are in
// c-note: unsafe; (signed char) is spelled as c_schar.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr c_uint) -> void {
    unsafe {
        if (((*p & (255 as c_uint)) as c_schar) == (17 as c_schar)
            || ((*p & (255 as c_uint)) as c_schar) == (18 as c_schar)) {
            return;
        } else {
            abort();
        }
    }
}
fn main() -> i32 {
    var i: i32 = 0x30011;
    unsafe {
        foo((&i) as ptr c_uint);
    }
    exit(0);
    return 0;
}
