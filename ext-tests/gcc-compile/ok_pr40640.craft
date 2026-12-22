// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40640.c
// tags: portable c89 needs-libc
// c-note: decode_opic_address/sim_io_printf_filtered2 are declared
// c-note: in an extern block. index is a var parameter because its
// c-note: address is passed out and it is reassigned by the callee.
// c-note: The switch becomes a match with no default arm.
extern "C" {
    fn decode_opic_address(p: ptr i32) -> void;
    fn sim_io_printf_filtered2(a: i32, b: c_uint) -> void;
}
fn hw_opic_io_read_buffer(var index: i32) -> void {
    var reg: c_uint = 0;
    decode_opic_address((&index) as ptr i32);
    match (index) {
        0 => { reg = 1; }
        default => { }
    }
    sim_io_printf_filtered2(index, reg);
}
