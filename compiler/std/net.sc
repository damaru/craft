// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/net.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - Ipv4Addr parse / Format round-trip:
//       theorem ipv4_roundtrip(a: Ipv4Addr) -> ... by test(sample(256))
//   - Ipv4Addr / Ipv6Addr / SocketAddr Eq laws (reflexive, symmetric, transitive).
//   - TcpStream / TcpListener / UdpSocket: valid socket fd closed exactly once
//     in Drop; blocking ops are cancellation points for `scope timeout(...)`.
// ============================================================================

use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use vec = include(std/vec.sc);
use error = include(std/error.sc);

struct SockAddr {
    family: i32,
    addr: [16]u8,
    port: u16,
    scope_id: u32,
}

extern "C" {
    fn sc_net_listen(a: ptr SockAddr, backlog: u32, out_h: ptr isize, bound: ptr SockAddr) -> c_int;
    fn sc_net_accept(h: isize, timeout_ms: u64, has_timeout: c_int, out_h: ptr isize, peer: ptr SockAddr) -> c_int;
    fn sc_net_connect(a: ptr SockAddr, timeout_ms: u64, has_timeout: c_int, out_h: ptr isize) -> c_int;
    fn sc_net_recv(h: isize, buf: ptr u8, cap: usize, timeout_ms: u64, has_timeout: c_int, got: ptr usize) -> c_int;
    fn sc_net_send(h: isize, buf: ptr u8, len: usize, timeout_ms: u64, has_timeout: c_int, sent: ptr usize) -> c_int;
    fn sc_net_udp_bind(a: ptr SockAddr, out_h: ptr isize, bound: ptr SockAddr) -> c_int;
    fn sc_net_recvfrom(h: isize, buf: ptr u8, cap: usize, timeout_ms: u64, has_timeout: c_int, got: ptr usize, from: ptr SockAddr) -> c_int;
    fn sc_net_sendto(h: isize, buf: ptr u8, len: usize, to: ptr SockAddr, sent: ptr usize) -> c_int;
    fn sc_net_close(h: isize) -> c_int;
    fn sc_net_resolve(host: ptr u8, host_len: usize, port: u16, out: ptr SockAddr, cap: usize, count: ptr usize) -> c_int;
}

// ---- Pure address types ----

pub enum AddrParseErr {
    InvalidSyntax,
    InvalidOctet,
    InvalidPort,
}

pub fn AddrParseErr.message(self: &AddrParseErr) -> str(static) {
    match *self {
        AddrParseErr.InvalidSyntax => { return "invalid address syntax"; }
        AddrParseErr.InvalidOctet  => { return "invalid IPv4 octet"; }
        AddrParseErr.InvalidPort   => { return "invalid port number"; }
    }
}

satisfy error.Error(AddrParseErr) {
    const message = AddrParseErr.message;
}

pub struct Ipv4Addr {
    pub a: u8,
    pub b: u8,
    pub c: u8,
    pub d: u8,
}

pub fn Ipv4Addr.new(a: u8, b: u8, c: u8, d: u8) -> Ipv4Addr {
    return Ipv4Addr { a: a, b: b, c: c, d: d };
}

pub fn Ipv4Addr.localhost() -> Ipv4Addr {
    return Ipv4Addr { a: 127, b: 0, c: 0, d: 1 };
}

pub fn Ipv4Addr.unspecified() -> Ipv4Addr {
    return Ipv4Addr { a: 0, b: 0, c: 0, d: 0 };
}

pub fn Ipv4Addr.to_u32(self: Ipv4Addr) -> u32 {
    return ((self.a as u32) << 24) | ((self.b as u32) << 16)
         | ((self.c as u32) << 8)  | (self.d as u32);
}

pub fn Ipv4Addr.from_u32(v: u32) -> Ipv4Addr {
    return Ipv4Addr {
        a: ((v >> 24) & 255) as u8,
        b: ((v >> 16) & 255) as u8,
        c: ((v >> 8) & 255) as u8,
        d: (v & 255) as u8,
    };
}

pub fn Ipv4Addr.equals(a: &Ipv4Addr, b: &Ipv4Addr) -> bool {
    return a.a == b.a && a.b == b.b && a.c == b.c && a.d == b.d;
}

// TODO(M7-RULES): replace `by assume` with `by proof` in M7.
satisfy PartialEq(Ipv4Addr) { const equals = Ipv4Addr.equals; }
satisfy Eq(Ipv4Addr) {
    theorem reflexive  by assume("Ipv4Addr.equals is reflexive on 4 u8 fields");
    theorem symmetric  by assume("Ipv4Addr.equals is symmetric on 4 u8 fields");
    theorem transitive by assume("Ipv4Addr.equals is transitive on 4 u8 fields");
}

// TODO(M7-RULES): theorem ipv4_parse_format_roundtrip by test(sample(256)).
pub fn parse_ipv4(s: str) -> Result(Ipv4Addr, AddrParseErr) {
    var parts: [4]u8;
    var part_idx: usize = 0;
    var i: usize = 0;
    while part_idx < 4 {
        if i >= s.len { return Err(AddrParseErr.InvalidSyntax); }
        var val: u32 = 0;
        var digits: usize = 0;
        while i < s.len {
            const ch: u8 = s[i];
            if ch == 46 { break; }
            if ch < 48 || ch > 57 { return Err(AddrParseErr.InvalidOctet); }
            val = val * 10 + ((ch - 48) as u32);
            if val > 255 { return Err(AddrParseErr.InvalidOctet); }
            digits = digits + 1;
            i = i + 1;
        }
        if digits == 0 { return Err(AddrParseErr.InvalidOctet); }
        parts[part_idx] = val as u8;
        part_idx = part_idx + 1;
        if part_idx < 4 {
            if i >= s.len || s[i] != 46 { return Err(AddrParseErr.InvalidSyntax); }
            i = i + 1;
        }
    }
    if i != s.len { return Err(AddrParseErr.InvalidSyntax); }
    return Ok(Ipv4Addr { a: parts[0], b: parts[1], c: parts[2], d: parts[3] });
}

pub fn Ipv4Addr.format(a: lifetime, self: &Ipv4Addr, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    match fmt.fmt_u8(&self.a, f) { Err(e) => { return Err(e); } Ok(_) => { } }
    match f.write_str(".") { Err(e) => { return Err(e); } Ok(_) => { } }
    match fmt.fmt_u8(&self.b, f) { Err(e) => { return Err(e); } Ok(_) => { } }
    match f.write_str(".") { Err(e) => { return Err(e); } Ok(_) => { } }
    match fmt.fmt_u8(&self.c, f) { Err(e) => { return Err(e); } Ok(_) => { } }
    match f.write_str(".") { Err(e) => { return Err(e); } Ok(_) => { } }
    return fmt.fmt_u8(&self.d, f);
}

pub struct Ipv6Addr {
    pub segs: [8]u16,
}

pub fn Ipv6Addr.localhost() -> Ipv6Addr {
    var s: [8]u16;
    var i: usize = 0;
    while i < 7 { s[i] = 0; i = i + 1; }
    s[7] = 1;
    return Ipv6Addr { segs: s };
}

pub enum IpAddr {
    V4(Ipv4Addr),
    V6(Ipv6Addr),
}

pub struct SocketAddr {
    pub ip: IpAddr,
    pub port: u16,
}

pub fn SocketAddr.v4(ip: Ipv4Addr, port: u16) -> SocketAddr {
    return SocketAddr { ip: IpAddr.V4(ip), port: port };
}

// ---- TCP & UDP sockets ----

// TODO(M7-RULES): TcpStream closes fd >= 0 once in Drop; read/write are
// cancellation points for `scope timeout(...)`.
pub struct TcpStream {
    fd: isize,
}

pub fn TcpStream.connect(host: str, port: u16) -> Result(TcpStream, rw.IoErr) {
    var sa: SockAddr;
    var i: usize = 0;
    while i < 16 { sa.addr[i] = 0; i = i + 1; }
    sa.family = 0; sa.port = 0; sa.scope_id = 0;
    if host.len == 0 {
        sa.family = 1;
        sa.port = port;
    } else {
        var count: usize = 0;
        unsafe {
            const rc: c_int = sc_net_resolve(raw_ptr(host), host.len, port, ^sa as ptr SockAddr, 1, ^count as ptr usize);
            if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
        }
    }
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_net_connect(^sa as ptr SockAddr, 0, 0, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(TcpStream { fd: fd });
}

pub fn TcpStream.read(self: ^TcpStream, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_net_recv(self.fd, raw_ptr(buf), cap, 0, 0, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn TcpStream.write(self: ^TcpStream, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_net_send(self.fd, raw_ptr(data), data.len, 0, 0, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn TcpStream.flush(self: ^TcpStream) -> Result(void, rw.IoErr) {
    const _ = self.fd;
    return Ok();
}

pub fn TcpStream.drop(self: ^TcpStream) -> void {
    if self.fd >= 0 {
        unsafe { sc_net_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(TcpStream) { const drop = TcpStream.drop; }
satisfy rw.Reader(TcpStream) { const read = TcpStream.read; }
satisfy rw.Writer(TcpStream) {
    const write = TcpStream.write;
    const flush = TcpStream.flush;
}

pub struct TcpListener {
    fd: isize,
}

pub fn TcpListener.bind(host: str, port: u16) -> Result(TcpListener, rw.IoErr) {
    var sa: SockAddr;
    var i: usize = 0;
    while i < 16 { sa.addr[i] = 0; i = i + 1; }
    sa.family = 0; sa.port = 0; sa.scope_id = 0;
    if host.len == 0 {
        sa.family = 1;
        sa.port = port;
    } else {
        var count: usize = 0;
        unsafe {
            const rc: c_int = sc_net_resolve(raw_ptr(host), host.len, port, ^sa as ptr SockAddr, 1, ^count as ptr usize);
            if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
        }
    }
    var fd: isize = -1;
    var bound: SockAddr;
    var j: usize = 0;
    while j < 16 { bound.addr[j] = 0; j = j + 1; }
    bound.family = 0; bound.port = 0; bound.scope_id = 0;
    unsafe {
        const rc: c_int = sc_net_listen(^sa as ptr SockAddr, 128, ^fd as ptr isize, ^bound as ptr SockAddr);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(TcpListener { fd: fd });
}

pub fn TcpListener.accept(self: &TcpListener) -> Result((TcpStream, SocketAddr), rw.IoErr) {
    var cfd: isize = -1;
    var peer: SockAddr;
    var i: usize = 0;
    while i < 16 { peer.addr[i] = 0; i = i + 1; }
    peer.family = 0; peer.port = 0; peer.scope_id = 0;
    unsafe {
        const rc: c_int = sc_net_accept(self.fd, 0, 0, ^cfd as ptr isize, ^peer as ptr SockAddr);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var sa: SocketAddr;
    if peer.family == 2 {
        var segs: [8]u16;
        var k: usize = 0;
        while k < 8 {
            segs[k] = ((peer.addr[k*2] as u16) << 8) | (peer.addr[k*2+1] as u16);
            k = k + 1;
        }
        sa = SocketAddr { ip: IpAddr.V6(Ipv6Addr { segs: segs }), port: peer.port };
    } else {
        sa = SocketAddr.v4(Ipv4Addr { a: peer.addr[0], b: peer.addr[1], c: peer.addr[2], d: peer.addr[3] }, peer.port);
    }
    return Ok((TcpStream { fd: cfd }, sa));
}

pub fn TcpListener.drop(self: ^TcpListener) -> void {
    if self.fd >= 0 {
        unsafe { sc_net_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(TcpListener) { const drop = TcpListener.drop; }

pub struct UdpSocket {
    fd: isize,
}

pub fn UdpSocket.bind(host: str, port: u16) -> Result(UdpSocket, rw.IoErr) {
    var sa: SockAddr;
    var i: usize = 0;
    while i < 16 { sa.addr[i] = 0; i = i + 1; }
    sa.family = 0; sa.port = 0; sa.scope_id = 0;
    if host.len == 0 {
        sa.family = 1;
        sa.port = port;
    } else {
        var count: usize = 0;
        unsafe {
            const rc: c_int = sc_net_resolve(raw_ptr(host), host.len, port, ^sa as ptr SockAddr, 1, ^count as ptr usize);
            if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
        }
    }
    var fd: isize = -1;
    var bound: SockAddr;
    var j: usize = 0;
    while j < 16 { bound.addr[j] = 0; j = j + 1; }
    bound.family = 0; bound.port = 0; bound.scope_id = 0;
    unsafe {
        const rc: c_int = sc_net_udp_bind(^sa as ptr SockAddr, ^fd as ptr isize, ^bound as ptr SockAddr);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(UdpSocket { fd: fd });
}

pub fn UdpSocket.send_to(self: &UdpSocket, data: []u8, dst: Ipv4Addr, port: u16) -> Result(usize, rw.IoErr) {
    var sa: SockAddr;
    var i: usize = 0;
    while i < 16 { sa.addr[i] = 0; i = i + 1; }
    sa.family = 1;
    sa.addr[0] = dst.a; sa.addr[1] = dst.b; sa.addr[2] = dst.c; sa.addr[3] = dst.d;
    sa.port = port; sa.scope_id = 0;
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_net_sendto(self.fd, raw_ptr(data), data.len, ^sa as ptr SockAddr, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn UdpSocket.recv_from(self: &UdpSocket, buf: ^[]u8) -> Result((usize, SocketAddr), rw.IoErr) {
    var n: usize = 0;
    var from: SockAddr;
    var i: usize = 0;
    while i < 16 { from.addr[i] = 0; i = i + 1; }
    from.family = 0; from.port = 0; from.scope_id = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_net_recvfrom(self.fd, raw_ptr(buf), cap, 0, 0, ^n as ptr usize, ^from as ptr SockAddr);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var sa: SocketAddr;
    if from.family == 2 {
        var segs: [8]u16;
        var k: usize = 0;
        while k < 8 {
            segs[k] = ((from.addr[k*2] as u16) << 8) | (from.addr[k*2+1] as u16);
            k = k + 1;
        }
        sa = SocketAddr { ip: IpAddr.V6(Ipv6Addr { segs: segs }), port: from.port };
    } else {
        sa = SocketAddr.v4(Ipv4Addr { a: from.addr[0], b: from.addr[1], c: from.addr[2], d: from.addr[3] }, from.port);
    }
    return Ok((n, sa));
}

pub fn UdpSocket.drop(self: ^UdpSocket) -> void {
    if self.fd >= 0 {
        unsafe { sc_net_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(UdpSocket) { const drop = UdpSocket.drop; }

pub fn resolve(host: str, port: u16) -> Result(vec.Vec(SocketAddr), rw.IoErr) {
    var addrs: [16]SockAddr;
    var count: usize = 0;
    var i: usize = 0;
    while i < 16 {
        var j: usize = 0;
        while j < 16 { addrs[i].addr[j] = 0; j = j + 1; }
        addrs[i].family = 0; addrs[i].port = 0; addrs[i].scope_id = 0;
        i = i + 1;
    }
    unsafe {
        const rc: c_int = sc_net_resolve(raw_ptr(host), host.len, port, ^addrs[0] as ptr SockAddr, 16, ^count as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var out: vec.Vec(SocketAddr) = vec.Vec.with_capacity(count);
    var k: usize = 0;
    while k < count {
        const sa: SockAddr = addrs[k];
        if sa.family == 2 {
            var segs: [8]u16;
            var t: usize = 0;
            while t < 8 {
                segs[t] = ((sa.addr[t*2] as u16) << 8) | (sa.addr[t*2+1] as u16);
                t = t + 1;
            }
            out.push(SocketAddr { ip: IpAddr.V6(Ipv6Addr { segs: segs }), port: sa.port });
        } else {
            out.push(SocketAddr.v4(Ipv4Addr { a: sa.addr[0], b: sa.addr[1], c: sa.addr[2], d: sa.addr[3] }, sa.port));
        }
        k = k + 1;
    }
    return Ok(out);
}
