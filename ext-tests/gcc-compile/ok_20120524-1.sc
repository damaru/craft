// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120524-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: CJPAT_Packet becomes a zero-filled var array. The
// c-note: __builtin_memcpy becomes the libc memcpy from cinclude
// c-note: string.h, with both pointers formed inside unsafe.
use sl = cinclude("string.h");
var CJPAT_Packet: [1508]c_char = [0, ..];
fn build_packet(port: i32, packet: ptr c_char) -> void {
    var srcp: ptr const void = null;
    var dstp: ptr void = null;
    unsafe {
        srcp = (&CJPAT_Packet[0]) as ptr const void;
        dstp = packet as ptr void;
    }
    var n: usize = sizeof([1508]c_char);
    var mr: ptr void = sl.memcpy(dstp, srcp, n);
}
