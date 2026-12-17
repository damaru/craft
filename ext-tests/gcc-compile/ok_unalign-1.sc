// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/unalign-1.c
// tags: portable c89 gcc-ext
// c-note: the packed attributes are dropped: both structs hold only
// c-note: char data (alignment 1), so the layout is unchanged
// c-note: unpacked. The (long long *) cast of valueField and the
// c-note: store through it are inside unsafe; the int function
// c-note: falls off the end in C, so a return 0 is added.
struct ptp_tlv_t {
    valueField: [2]c_char
}
struct ptp_message_announce_t {
    stepsRemoved: c_char,
    tlv: [1]ptp_tlv_t
}
extern "C" {
    fn f(p: ptr ptp_message_announce_t) -> void;
}
fn ptplib_send_announce(sequenceId: i32, i: i32) -> i32 {
    var tx_packet: ptp_message_announce_t = ptp_message_announce_t { stepsRemoved: 0, tlv: [ptp_tlv_t { valueField: [0, 0] }] };
    unsafe {
        var lp: ptr c_longlong = (((&tx_packet.tlv[0 as usize].valueField[0]) as ptr c_char) as ptr c_longlong);
        lp[sequenceId as usize] = i as c_longlong;
    }
    f((&tx_packet) as ptr ptp_message_announce_t);
    return 0;
}
