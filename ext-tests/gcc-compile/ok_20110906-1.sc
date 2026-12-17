// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20110906-1.c
// tags: portable c89
// c-note: the const pointer p initialized from integer constant
// c-note: 0x4A004100 becomes a var global set inside unsafe in foo
// c-note: (integer-to-pointer casts need unsafe). volatile is dropped.
// c-note: The volatile self-assignment is sequenced through a local.
struct a {
    a: c_uint,
    b: c_uint
}
var p: ptr a = null;
fn foo() -> void {
    var i: c_uint = 0;
    var addr: c_ulong = 1241530624;
    unsafe {
        p = addr as ptr a;
    }
    var x: [3]ptr c_uint = [null, null, null];
    unsafe {
        x[0] = (&(*p).a) as ptr c_uint;
        x[1] = (&(*p).b) as ptr c_uint;
    }
    var xv: ptr c_uint = null;
    unsafe {
        xv = x[i as usize];
        *xv = *xv;
    }
}
