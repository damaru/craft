// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080613-1.c
// tags: portable c99 gcc-ext needs-libc
// c-note: size_t is spelled usize and sa_family_t c_ushort. The
// c-note: anonymous union inside in6_addr is named in6_u_union at
// c-note: file scope; __extension__ is dropped. The flexible array
// c-note: member __cmsg_data [] is widened to [1]c_uchar (indexing a
// c-note: [0]T member is rejected even for its address). __builtin_
// c-note: memcpy is rewritten as libc memcpy via cinclude string.h.
// c-note: inline is dropped to a plain fn. cmsg_put and hop_sendmsg
// c-note: have no return in C; return cm / return 0 are added. The
// c-note: static src_addr is a var global read inside unsafe.
use st = cinclude("string.h");
struct cmsghdr {
    cmsg_len: usize,
    __cmsg_data: [1]c_uchar
}
struct in6_u_union {
    u6_addr32: [4]c_uint
}
struct in6_addr {
    in6_u: in6_u_union
}
struct sockaddr_in {
    sin_family: c_ushort
}
struct in6_pktinfo {
    ipi6_addr: in6_addr
}
union sockaddr_any {
    sin: sockaddr_in
}
var src_addr: sockaddr_any = sockaddr_any { sin: sockaddr_in { sin_family: 0 } };
fn cmsg_put(cm: ptr cmsghdr, type_val: i32, data: ptr void, len: usize) -> ptr cmsghdr {
    var dp: ptr void = null;
    unsafe {
        dp = (&((*cm).__cmsg_data[0 as usize])) as ptr void;
    }
    st.memcpy(dp, data, len);
    return cm;
}
fn hop_sendmsg(fd: i32) -> i32 {
    var cm: ptr cmsghdr = null;
    var fam: c_ushort = 0;
    unsafe {
        fam = src_addr.sin.sin_family;
    }
    if (fam != (0 as c_ushort)) {
        if (fam == (2 as c_ushort)) {
            var info: in6_pktinfo = in6_pktinfo { ipi6_addr: in6_addr { in6_u: in6_u_union { u6_addr32: [0, ..] } } };
            cm = cmsg_put(cm, 50, (&info) as ptr void, sizeof(in6_pktinfo));
        }
    }
    return 0;
}
