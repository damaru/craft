// Runtime test for std/net pure address surface.
use net = include(std/net.sc);

pub fn main() -> i32 {
    const a = net.Ipv4Addr.new(127, 0, 0, 1);
    if !a.is_loopback() { return 1; }
    if a.is_unspecified() { return 2; }
    const b = net.Ipv4Addr.new(10, 1, 2, 3);
    if !b.is_private() { return 3; }
    if b.is_loopback() { return 4; }
    const c = net.Ipv4Addr.new(169, 254, 1, 1);
    if !c.is_link_local() { return 5; }
    const d = net.Ipv4Addr.new(224, 0, 0, 1);
    if !d.is_multicast() { return 6; }

    if !net.LOCALHOST_V4.is_loopback() { return 7; }
    if !net.UNSPECIFIED_V4.is_unspecified() { return 8; }
    const v6 = net.Ipv6Addr.localhost();
    if !v6.is_loopback() { return 9; }
    if v6.is_multicast() { return 10; }
    const segs: [8]u16 = v6.segments();
    if segs[7] != 1 { return 11; }
    if !net.LOCALHOST_V6.is_loopback() { return 12; }
    return 0;
}
