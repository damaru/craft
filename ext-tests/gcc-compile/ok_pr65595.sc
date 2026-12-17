// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65595.c
// tags: portable c99
// c-note: The anonymous inner struct in in6_addr gets the name in6_inner.
// c-note: memcpy and ip6_route_output are extern C declarations with c99.sc
// c-note: spellings. The null destination is a typed local (TI-24). The
// c-note: struct and int globals are copied inside unsafe before the
// c-note: by-value call.
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn ip6_route_output(av: foo, bv: i32) -> void;
}
struct in6_inner {
    u6_addr32: [4]i32
}
struct in6_addr {
    inner: in6_inner
}
struct foo {
    daddr: in6_addr,
    saddr: in6_addr
}
var a: foo = foo { daddr: in6_addr { inner: in6_inner { u6_addr32: [0, ..] } }, saddr: in6_addr { inner: in6_inner { u6_addr32: [0, ..] } } };
var b: i32 = 0;
fn find_route_ipv6(p1: ptr in6_addr) -> void {
    if (p1 != null) {
        var dst: ptr void = null;
        var mr: ptr void = null;
        unsafe {
            mr = memcpy(dst, p1 as ptr const void, sizeof(in6_addr));
        }
    }
    var acopy: foo = foo { daddr: in6_addr { inner: in6_inner { u6_addr32: [0, ..] } }, saddr: in6_addr { inner: in6_inner { u6_addr32: [0, ..] } } };
    var bv: i32 = 0;
    unsafe {
        acopy = a;
        bv = b;
    }
    ip6_route_output(acopy, bv);
}
fn cxgbi_ep_connect() -> void {
    find_route_ipv6(null);
}
