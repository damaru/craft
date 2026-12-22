// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/981206-1.c
// tags: portable c89 needs-libc
// c-note: static unsigned short globals x/y become var globals whose
// c-note: accesses are in unsafe.
var x: c_ushort = 0;
var y: c_ushort = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo() -> void {
    unsafe {
        x = 0x345 as c_ushort;
        y = 0x567 as c_ushort;
    }
}
fn main() -> i32 {
    foo();
    unsafe {
        if (x != (0x345 as c_ushort) || y != (0x567 as c_ushort)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
