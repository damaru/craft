// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55955.c
// tags: portable c89
// c-note: the integer-to-pointer cast of 0x100000 and the
// c-note: dereference are inside unsafe; the %= is sequenced as a
// c-note: read-modify-write. The inner loop counter is a local
// c-note: stored to the global b each iteration.
var b: i32 = 0;
fn foo(x: i32) -> void {
    for (var a: i32 = x; a < 2; a += 1) {
        for (var bv: i32 = 0; bv < 2; bv += 1) {
            unsafe {
                b = bv;
                var addr: c_ulong = 1048576;
                var p: ptr c_ushort = addr as ptr c_ushort;
                *p = *p % (46 as c_ushort);
            }
        }
    }
}
