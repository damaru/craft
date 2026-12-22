// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/981107-1.c
// tags: portable c89
// c-note: the bodiless call prototype becomes an extern declaration.
// c-note: The address-of cast to unsigned long is inside unsafe,
// c-note: taking the address first.
extern "C" {
    fn call() -> void;
}
fn seed() -> c_ulong {
    var u: c_ulong = 0;
    call();
    var addr: c_ulong = 0;
    unsafe {
        addr = ((&u) as ptr void) as c_ulong;
    }
    u = (26107 as c_ulong) * addr;
    return u;
}
