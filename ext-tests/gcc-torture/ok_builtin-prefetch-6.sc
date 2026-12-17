// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtin-prefetch-6.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: the __builtin_prefetch loops are dropped (prefetch of the invalid
// c-note: addresses is the no-harm part under test and has no SafeC
// c-note: equivalent); init_addrs is kept, filling bad_addr with (1UL << i)
// c-note: pointers inside unsafe. <limits.h> is dropped with the loops.

extern "C" {
    fn exit(status: c_int) -> void;
}
var bad_addr: [65]ptr i32 = [null, ..];
var arr_used: i32 = 0;
fn init_addrs() -> void {
    var bits: i32 = (sizeof(ptr void) * (8 as usize)) as i32;
    for (var i: i32 = 0; i < bits; i += 1) {
        unsafe {
            bad_addr[i as usize] = (((1 as c_ulong) << (i as c_ulong)) as usize) as ptr i32;
        }
    }
    unsafe {
        arr_used = bits + 1;
    }
}
fn prefetch_for_read() -> void {
}
fn prefetch_for_write() -> void {
}
fn main() -> i32 {
    init_addrs();
    prefetch_for_read();
    prefetch_for_write();
    exit(0);
    return 0;
}
