// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44043.c
// tags: portable c99 gcc-ext
// c-note: dg option -fpermissive dropped. The __kernel_size_t/size_t
// c-note: typedef chain is spelled with usize directly. The anonymous
// c-note: enum { IPPROTO_ICMP = 1 } is named proto_enum; the comparison
// c-note: uses its value 1. The 1-bit fields recverr/hdrincl become
// c-note: plain c_uchar fields (layout not observed). Anonymous
// c-note: struct/union members are named. struct sock/net/iovec are
// c-note: only pointed to, so they get empty definitions. Parameters
// c-note: named in/out are renamed in_dev/out_dev (in is reserved).
// c-note: skb_dst's empty body gets a null return. The implicit kernel
// c-note: helpers nf_hook_thresh/ip_local_error/icmp_out_count are
// c-note: declared extern. The thresh argument -((int)(~0U>>1))-1 is
// c-note: INT_MIN, sequenced through a temp. The goto out to a
// c-note: while(0) tail becomes the else structure of the flags test.
type __u8 = c_uchar;
type __u16 = c_ushort;
type __u32 = c_uint;
type __be16 = c_ushort;
type __be32 = c_uint;
struct iovec {
}
struct msghdr {
    msg_iov: ptr iovec,
    msg_flags: c_uint
}
enum proto_enum {
    IPPROTO_ICMP = 1
}
struct sk_buff {
}
struct net_device {
    mtu: c_uint
}
struct net {
}
struct dst_entry {
    dev: ptr net_device,
    output: (ptr sk_buff) -> i32
}
enum nf_inet_hooks {
    NF_INET_LOCAL_OUT
}
struct sock {
}
fn skb_dst(skb: ptr const sk_buff) -> ptr dst_entry {
    return null;
}
extern "C" {
    fn nf_hook_thresh(pf: __u8, hook: c_uint, skb: ptr sk_buff, in_dev: ptr net_device, out_dev: ptr net_device, okfn: (ptr sk_buff) -> i32, thresh: i32) -> c_int;
    fn ip_local_error(sk: ptr sock, code: c_int, dst: __be32, dport: __be16, mtu: c_uint) -> c_int;
    fn icmp_out_count(netp: ptr net, typ: __u8) -> c_int;
    fn inet_sk(s: ptr sock) -> ptr inet_sock;
    fn sock_net(s: ptr sock) -> ptr net;
    fn skb_transport_header(skb: ptr sk_buff) -> ptr void;
}
struct anon_cork {
}
struct inet_sock {
    inet_dport: __be16,
    recverr: __u8,
    hdrincl: __u8,
    cork: anon_cork
}
struct iphdr {
    protocol: __u8
}
struct icmphdr {
    type_code: __u8
}
union rtable_u {
    dst: dst_entry
}
struct rtable {
    u: rtable_u,
    rt_dst: __be32
}
fn NF_HOOK_THRESH(pf: __u8, hook: c_uint, skb: ptr sk_buff, in_dev: ptr net_device, out_dev: ptr net_device, okfn: (ptr sk_buff) -> i32, thresh: i32) -> i32 {
    var ret: i32 = nf_hook_thresh(pf, hook, skb, in_dev, out_dev, okfn, thresh) as i32;
    if (ret == 1) {
        ret = okfn(skb);
    }
    return ret;
}
fn NF_HOOK(pf: __u8, hook: c_uint, skb: ptr sk_buff, in_dev: ptr net_device, out_dev: ptr net_device, okfn: (ptr sk_buff) -> i32) -> i32 {
    var maxv: i32 = 2147483647;
    var thresh_val: i32 = (0 - maxv) - 1;
    return NF_HOOK_THRESH(pf, hook, skb, in_dev, out_dev, okfn, thresh_val);
}
fn dst_output(skb: ptr sk_buff) -> i32 {
    var dstp: ptr dst_entry = null;
    var outfn: (ptr sk_buff) -> i32 = null;
    unsafe {
        dstp = skb_dst(skb);
        outfn = (*dstp).output;
    }
    return outfn(skb);
}
fn raw_send_hdrinc(sk: ptr sock, from: ptr void, length: usize, rt: ptr rtable, flags: c_uint) -> i32 {
    var inet: ptr inet_sock = inet_sk(sk);
    var netp: ptr net = sock_net(sk);
    var iph: ptr iphdr = null;
    var skb: ptr sk_buff = null;
    var limit_mtu: c_uint = 0;
    var cond_len: bool = false;
    unsafe {
        limit_mtu = (*((*rt).u.dst.dev)).mtu;
        cond_len = length > (limit_mtu as usize);
    }
    if (cond_len) {
        var rt_dst_v: __be32 = 0;
        var dport_v: __be16 = 0;
        unsafe {
            rt_dst_v = (*rt).rt_dst;
            dport_v = (*inet).inet_dport;
        }
        ip_local_error(sk, 90, rt_dst_v, dport_v, limit_mtu);
    }
    if ((flags & 16) == 0) {
        var proto: __u8 = 0;
        unsafe {
            proto = (*iph).protocol;
        }
        if (proto == (1 as __u8)) {
            var thdr: ptr void = skb_transport_header(skb);
            var itype: __u8 = 0;
            unsafe {
                itype = (*(thdr as ptr icmphdr)).type_code;
            }
            icmp_out_count(netp, itype);
        }
        var hookv: c_uint = 0;
        var nulldev: ptr net_device = null;
        var devp: ptr net_device = null;
        unsafe {
            devp = (*rt).u.dst.dev;
        }
        NF_HOOK(2, hookv, skb, nulldev, devp, dst_output);
    }
    return 0;
}
fn raw_sendmsg(sk: ptr sock, msg: ptr msghdr, len: usize) -> i32 {
    var iovp: ptr void = null;
    var mflags: c_uint = 0;
    var nullrt: ptr rtable = null;
    unsafe {
        iovp = (*msg).msg_iov as ptr void;
        mflags = (*msg).msg_flags;
    }
    raw_send_hdrinc(sk, iovp, len, nullrt, mflags);
    return 0;
}
