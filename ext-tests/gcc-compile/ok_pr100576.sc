// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr100576.c
// tags: portable c89 needs-libc
// c-note: memcmp is an extern "C" declaration (TI-42: cinclude
// c-note: string.h has no memcmp). __builtin_abort becomes the libc
// c-note: abort call. sizeof v is spelled with the array type.
const v: [1]c_char = [0x12 as c_char];
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
use sb = cinclude("stdlib.h");
fn foo(p: ptr const c_char) -> void {
    var b: i32 = sizeof([1]c_char) as i32;
    var pv: ptr const void = null;
    var vv: ptr const void = null;
    unsafe {
        pv = p as ptr const void;
        vv = (&v[0]) as ptr const void;
    }
    var nc: c_int = memcmp(pv, vv, b as usize);
    var n: i32 = nc as i32;
    if (n != 0) {
        sb.abort();
    }
}
