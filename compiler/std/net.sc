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

extern "C" {
    fn sc_net_tcp_listen(host: ptr u8, host_len: usize, port: u16, out_fd: ptr isize) -> c_int;
    fn sc_net_tcp_accept(fd: isize, out_client: ptr isize, out_ip4: ptr u32, out_port: ptr u16) -> c_int;
    fn sc_net_tcp_connect(host: ptr u8, host_len: usize, port: u16, out_fd: ptr isize) -> c_int;
    fn sc_net_read(fd: isize, buf: ptr u8, cap: usize, out_n: ptr usize) -> c_int;
    fn sc_net_write(fd: isize, buf: ptr u8, len: usize, out_n: ptr usize) -> c_int;
    fn sc_net_close(fd: isize) -> void;
    fn sc_net_udp_bind(host: ptr u8, host_len: usize, port: u16, out_fd: ptr isize) -> c_int;
    fn sc_net_udp_send_to(fd: isize, buf: ptr u8, len: usize, ip4: u32, port: u16, out_n: ptr usize) -> c_int;
    fn sc_net_udp_recv_from(fd: isize, buf: ptr u8, cap: usize, out_n: ptr usize,
                            out_ip4: ptr u32, out_port: ptr u16) -> c_int;
    fn sc_net_resolve(host: ptr u8, host_len: usize, port: u16,
                      out_ip4s: ptr u32, cap: usize, out_n: ptr usize) -> c_int;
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
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_net_tcp_connect(raw_ptr(host), host.len, port, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(TcpStream { fd: fd });
}

pub fn TcpStream.read(self: ^TcpStream, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_net_read(self.fd, raw_ptr(buf), cap, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn TcpStream.write(self: ^TcpStream, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_net_write(self.fd, raw_ptr(data), data.len, ^n as ptr usize);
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
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_net_tcp_listen(raw_ptr(host), host.len, port, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(TcpListener { fd: fd });
}

pub fn TcpListener.accept(self: &TcpListener) -> Result((TcpStream, SocketAddr), rw.IoErr) {
    var cfd: isize = -1;
    var ip4: u32 = 0;
    var port: u16 = 0;
    unsafe {
        const rc: c_int = sc_net_tcp_accept(self.fd, ^cfd as ptr isize,
                                            ^ip4 as ptr u32, ^port as ptr u16);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok((TcpStream { fd: cfd }, SocketAddr.v4(Ipv4Addr.from_u32(ip4), port)));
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
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_net_udp_bind(raw_ptr(host), host.len, port, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(UdpSocket { fd: fd });
}

pub fn UdpSocket.send_to(self: &UdpSocket, data: []u8, dst: Ipv4Addr, port: u16) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_net_udp_send_to(self.fd, raw_ptr(data), data.len,
                                             dst.to_u32(), port, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn UdpSocket.recv_from(self: &UdpSocket, buf: ^[]u8) -> Result((usize, SocketAddr), rw.IoErr) {
    var n: usize = 0;
    var ip4: u32 = 0;
    var port: u16 = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_net_udp_recv_from(self.fd, raw_ptr(buf), cap,
                                               ^n as ptr usize, ^ip4 as ptr u32, ^port as ptr u16);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok((n, SocketAddr.v4(Ipv4Addr.from_u32(ip4), port)));
}

pub fn UdpSocket.drop(self: ^UdpSocket) -> void {
    if self.fd >= 0 {
        unsafe { sc_net_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(UdpSocket) { const drop = UdpSocket.drop; }

pub fn resolve(host: str, port: u16) -> Result(vec.Vec(SocketAddr), rw.IoErr) {
    var ips: [16]u32;
    var count: usize = 0;
    unsafe {
        const rc: c_int = sc_net_resolve(raw_ptr(host), host.len, port,
                                         raw_ptr(ips), 16, ^count as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    var out: vec.Vec(SocketAddr) = vec.Vec.with_capacity(count);
    var i: usize = 0;
    while i < count {
        out.push(SocketAddr.v4(Ipv4Addr.from_u32(ips[i]), port));
        i = i + 1;
    }
    return Ok(out);
}
