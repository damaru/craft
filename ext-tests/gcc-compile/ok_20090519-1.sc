// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090519-1.c
// tags: portable c89
// c-note: the __pmDecodeXtendError prototype becomes an extern "C"
// c-note: declaration. The int-to-struct-pointer cast and the
// c-note: self-assignment through it are inside unsafe.
struct __pmPDUInfo {
    licensed: i32
}
extern "C" {
    fn __pmDecodeXtendError(p: ptr i32) -> void;
}
fn do_handshake() -> void {
    var pduinfo: ptr __pmPDUInfo = null;
    var challenge: i32 = 0;
    __pmDecodeXtendError((&challenge) as ptr i32);
    unsafe {
        pduinfo = (&challenge) as ptr __pmPDUInfo;
        *pduinfo = *pduinfo;
    }
}
