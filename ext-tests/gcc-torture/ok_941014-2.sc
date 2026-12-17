// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941014-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: volatile on the pointer is dropped (no SafeC spelling).
// c-note: malloc comes from cinclude <stdlib.h> and its ptr void
// c-note: result is cast inside unsafe; field accesses through the
// c-note: pointer and pointer-to-integer casts are inside unsafe.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
struct foo_t { a: c_ushort, b: c_ushort }
fn a1(offset: c_ulong) -> void {
    var _o: c_ulong = offset;
}
fn f() -> ptr foo_t {
    var foo_p: ptr foo_t = null;
    unsafe {
        foo_p = libc.malloc(sizeof(foo_t)) as ptr foo_t;
        a1(((foo_p as usize) as c_ulong) - (30 as c_ulong));
        if (((*foo_p).a & (0xf000 as c_ushort)) != (0 as c_ushort)) {
            io.printf("%d\n", (*foo_p).a as c_int);
        }
        (*foo_p).b = (0x0100 as c_ushort);
        a1(((foo_p as usize) as c_ulong) + (2 as c_ulong));
        a1(((foo_p as usize) as c_ulong) - (30 as c_ulong));
    }
    return foo_p;
}
fn main() -> i32 {
    var foo_p: ptr foo_t = f();
    unsafe {
        if ((*foo_p).b != (0x0100 as c_ushort)) {
            libc.abort();
        }
    }
    libc.exit(0);
    return 0;
}
