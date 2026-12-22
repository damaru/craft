// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34113.c
// tags: portable c89
// c-note: the (void **) cast of &addr is sequenced through a temp inside
// c-note: unsafe; addr[0] is read inside unsafe and cast to uchar.
struct sockaddr_in { sin_addr: i32 }
fn ConvertAddr(saddr: ptr sockaddr_in, addr: ptr ptr void) -> void {
    unsafe {
        *addr = (&(*saddr).sin_addr) as ptr void;
    }
}
fn EnableLocalHost(ifa_addr: ptr sockaddr_in) -> c_uchar {
    var addr: ptr c_char = null;
    var ap: ptr ptr void = null;
    unsafe {
        ap = (&addr) as ptr ptr void;
    }
    ConvertAddr(ifa_addr, ap);
    var res: c_uchar = 0;
    unsafe {
        res = addr[0 as usize] as c_uchar;
    }
    return res;
}
