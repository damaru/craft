// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr111613.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the unsigned 1-bit fields are used only as 0/1 storage, so they
// c-note: become plain c_uint fields (struct renamed bitfield_s);
// c-note: sizeof(*b) becomes sizeof(bitfield_s); malloc comes from
// c-note: cinclude stdlib.h and its cast and the field stores are in unsafe;
// c-note: noinline dropped.
extern "C" {
    fn abort() -> void;
}
use libc = cinclude("stdlib.h");
struct bitfield_s { field1: c_uint, field2: c_uint, field3: c_uint }
fn set_fields(b: ptr bitfield_s) -> void {
    var bp: ptr bitfield_s = b;
    unsafe {
        (*bp).field1 = 1 as c_uint;
        (*bp).field2 = 1 as c_uint;
    }
}
fn new_bitfield() -> ptr bitfield_s {
    var b: ptr bitfield_s = null;
    unsafe {
        b = libc.malloc(sizeof(bitfield_s)) as ptr bitfield_s;
        (*b).field3 = 1 as c_uint;
    }
    set_fields(b);
    return b;
}
fn main() -> i32 {
    var b: ptr bitfield_s = new_bitfield();
    var f3: c_uint = 0;
    unsafe {
        f3 = (*b).field3;
    }
    if (f3 != (1 as c_uint)) {
        abort();
    }
    return 0;
}
