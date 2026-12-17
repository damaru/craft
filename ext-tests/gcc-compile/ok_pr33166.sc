// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33166.c
// tags: portable c89
// c-note: addr is a var parameter because its address is taken and written
// c-note: through ConvertAddr. The (void **) cast of &addr is sequenced
// c-note: through a temp inside unsafe; addr[0]/addr[3] reads go through
// c-note: i32 temps.
fn ConvertAddr(saddr: ptr c_char, addr: ptr ptr void) -> void {
    unsafe {
        *addr = (&saddr) as ptr void;
    }
}
fn DefineSelf(var addr: ptr c_char) -> void {
    var ap: ptr ptr void = null;
    unsafe {
        ap = (&addr) as ptr ptr void;
    }
    ConvertAddr(addr, ap);
    var c0: i32 = 0;
    var c3: i32 = 0;
    unsafe {
        c0 = addr[0 as usize] as i32;
        c3 = addr[3 as usize] as i32;
    }
    if (c0 == 127 && c3 == 1) { }
}
