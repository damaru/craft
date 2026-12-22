// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030330-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_constant_p(delay) is false for the runtime parameter
// c-note: delay, so the link_error call is dropped; static is dropped and
// c-note: delay_time += delay is spelled with C's unsigned promotion.
fn usb_hub_port_wait_reset(delay: c_uint) -> void {
    for (var delay_time: i32 = 0; delay_time < 500; delay_time = (((delay_time as c_uint) + delay) as i32)) {
    }
}
fn main() -> i32 {
    return 0;
}
