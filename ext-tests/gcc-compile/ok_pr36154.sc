// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36154.c
// tags: portable c89 needs-cpp needs-libc
// c-note: the dg -fpermissive line is dropped. The packed attribute is
// c-note: dropped: packet follows two c_ushort fields, so its offset is
// c-note: unchanged unpacked. The flexible packet[] is widened to [1].
// c-note: memcmp is hand-declared (absent from c99.sc). The packet
// c-note: address of the var global is taken inside unsafe.
struct eth_test_pkt { len: c_ushort, ctr: c_ushort, packet: [1]c_uchar }
var pkt_unaligned: eth_test_pkt = eth_test_pkt { len: 0, ctr: 0, packet: [252 as c_uchar] };
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn cmd_unaligned(p: ptr const void) -> i32 {
    var pp: ptr const void = null;
    unsafe {
        pp = (&pkt_unaligned.packet[0]) as ptr const void;
    }
    var r: c_int = memcmp(p, pp, 1 as usize);
    return r as i32;
}
