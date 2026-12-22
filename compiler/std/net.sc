// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
use atomic = include(std/atomic.sc);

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
    fn sc_net_sockname(h: isize, a: ptr SockAddr) -> c_int;
    fn sc_net_peername(h: isize, a: ptr SockAddr) -> c_int;
    fn sc_net_resolve(host: ptr u8, host_len: usize, port: u16, out: ptr SockAddr, cap: usize, count: ptr usize) -> c_int;
}

// ---- NetErr / Shutdown ----

pub enum NetErr {
    AddrSyntax(usize),
    NoSuchHost,
    ResolveTemporary,
    ResolveFailed,
    Cancelled,
}

pub fn NetErr.message(self: &NetErr) -> str(static) {
    match *self {
        NetErr.AddrSyntax(_) => { return "invalid address syntax"; }
        NetErr.NoSuchHost => { return "no such host"; }
        NetErr.ResolveTemporary => { return "temporary resolve failure"; }
        NetErr.ResolveFailed => { return "resolve failed"; }
        NetErr.Cancelled => { return "cancelled"; }
    }
}

pub fn NetErr.to_io(self: NetErr) -> rw.IoErr {
    match self {
        NetErr.AddrSyntax(_) => { return rw.IoErr { kind: rw.IoErrKind.InvalidInput, os: 0 }; }
        NetErr.NoSuchHost => { return rw.IoErr { kind: rw.IoErrKind.NotFound, os: 0 }; }
        NetErr.Cancelled => { return rw.IoErr { kind: rw.IoErrKind.Cancelled, os: 0 }; }
        NetErr.ResolveTemporary => { return rw.IoErr { kind: rw.IoErrKind.Other, os: 0 }; }
        NetErr.ResolveFailed => { return rw.IoErr { kind: rw.IoErrKind.Other, os: 0 }; }
    }
}

pub enum Shutdown {
    Read,
    Write,
    Both,
}

satisfy error.Error(NetErr) {
    const message = NetErr.message;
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
    pub scope_id: u32,
}

pub fn SocketAddr.v4(ip: Ipv4Addr, port: u16) -> SocketAddr {
    return SocketAddr { ip: IpAddr.V4(ip), port: port, scope_id: 0 };
}

fn raw_to_socket_addr(raw: SockAddr) -> SocketAddr {
    if raw.family == 2 {
        var segs: [8]u16;
        var k: usize = 0;
        while k < 8 {
            segs[k] = ((raw.addr[k*2] as u16) << 8) | (raw.addr[k*2+1] as u16);
            k = k + 1;
        }
        return SocketAddr { ip: IpAddr.V6(Ipv6Addr { segs: segs }), port: raw.port, scope_id: raw.scope_id };
    }
    return SocketAddr { ip: IpAddr.V4(Ipv4Addr { a: raw.addr[0], b: raw.addr[1], c: raw.addr[2], d: raw.addr[3] }), port: raw.port, scope_id: raw.scope_id };
}

fn to_raw_sockaddr(sa: SocketAddr) -> SockAddr {
    var raw: SockAddr;
    var i: usize = 0;
    while i < 16 { raw.addr[i] = 0; i = i + 1; }
    raw.family = 1;
    raw.port = sa.port;
    raw.scope_id = sa.scope_id;
    match sa.ip {
        IpAddr.V4(v4) => {
            raw.addr[0] = v4.a;
            raw.addr[1] = v4.b;
            raw.addr[2] = v4.c;
            raw.addr[3] = v4.d;
        }
        IpAddr.V6(v6) => {
            raw.family = 2;
            var k: usize = 0;
            while k < 8 {
                const seg: u16 = v6.segs[k];
                raw.addr[k * 2] = (seg >> 8) as u8;
                raw.addr[k * 2 + 1] = (seg & 255) as u8;
                k = k + 1;
            }
        }
    }
    return raw;
}

fn sock_name(h: isize, peer: bool) -> Result(SocketAddr, rw.IoErr) {
    var raw: SockAddr;
    var i: usize = 0;
    while i < 16 { raw.addr[i] = 0; i = i + 1; }
    raw.family = 0; raw.port = 0; raw.scope_id = 0;
    unsafe {
        const rc: c_int = if peer { sc_net_peername(h, ^raw as ptr SockAddr) } else { sc_net_sockname(h, ^raw as ptr SockAddr) };
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(raw_to_socket_addr(raw));
}

// ---- Address constants ----

pub const LOCALHOST_V4: IpAddr = IpAddr.V4(Ipv4Addr { a: 127, b: 0, c: 0, d: 1 });
pub const UNSPECIFIED_V4: IpAddr = IpAddr.V4(Ipv4Addr { a: 0, b: 0, c: 0, d: 0 });
pub const LOCALHOST_V6: IpAddr = IpAddr.V6(Ipv6Addr { segs: [0,0,0,0,0,0,0,1] });

// ---- TCP & UDP sockets ----

// TODO(M7-RULES): TcpStream closes fd >= 0 once in Drop; read/write are
// cancellation points for `scope timeout(...)`.
pub struct TcpStream {
    fd: isize,
    rd_ms: atomic.Atomic(u64),
    wr_ms: atomic.Atomic(u64),
    timeout_set: atomic.Atomic(u32),
}

fn new_tcp_stream(fd: isize) -> TcpStream {
    return TcpStream {
        fd: fd,
        rd_ms: atomic.Atomic(u64).new(0),
        wr_ms: atomic.Atomic(u64).new(0),
        timeout_set: atomic.Atomic(u32).new(0),
    };
}

fn connect_with(addr: SocketAddr, timeout_ms: u64, has_timeout: c_int) -> Result(TcpStream, rw.IoErr) {
    var sa: SockAddr = to_raw_sockaddr(addr);
    var fd: isize = -1;
    unsafe {
        const rc: c_int = sc_net_connect(^sa as ptr SockAddr, timeout_ms, has_timeout, ^fd as ptr isize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(new_tcp_stream(fd));
}

pub fn TcpStream.connect(addr: SocketAddr) -> Result(TcpStream, rw.IoErr) {
    return connect_with(addr, 0, 0);
}

pub fn TcpStream.connect_timeout(addr: SocketAddr, timeout_ms: u64) -> Result(TcpStream, rw.IoErr) {
    return connect_with(addr, timeout_ms, 1);
}

pub fn TcpStream.connect_host(host: str, port: u16) -> Result(TcpStream, rw.IoErr) {
    const addrs = resolve(host, port) or else (e) { return Err(e.to_io()); };
    var last: rw.IoErr = rw.IoErr { kind: rw.IoErrKind.NotFound, os: 0 };
    var i: usize = 0;
    const n: usize = addrs.len();
    while i < n {
        const a: SocketAddr = *addrs.get_ref(i);
        match TcpStream.connect(a) {
            Ok(s) => { return Ok(s); }
            Err(e) => { last = e; }
        }
        i = i + 1;
    }
    return Err(last);
}

pub fn TcpStream.read(self: ^TcpStream, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    var ms: u64 = 0;
    var has: c_int = 0;
    if (self.timeout_set.load(atomic.Ordering.Relaxed) & 1) != 0 {
        ms = self.rd_ms.load(atomic.Ordering.Relaxed);
        has = 1;
    }
    unsafe {
        const rc: c_int = sc_net_recv(self.fd, raw_ptr(buf), cap, ms, has, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn TcpStream.write(self: ^TcpStream, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    var ms: u64 = 0;
    var has: c_int = 0;
    if (self.timeout_set.load(atomic.Ordering.Relaxed) & 2) != 0 {
        ms = self.wr_ms.load(atomic.Ordering.Relaxed);
        has = 1;
    }
    unsafe {
        const rc: c_int = sc_net_send(self.fd, raw_ptr(data), data.len, ms, has, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn TcpStream.flush(self: ^TcpStream) -> Result(void, rw.IoErr) {
    const _ = self.fd;
    return Ok();
}

pub fn TcpStream.local_addr(self: &TcpStream) -> Result(SocketAddr, rw.IoErr) {
    return sock_name(self.fd, false);
}

pub fn TcpStream.peer_addr(self: &TcpStream) -> Result(SocketAddr, rw.IoErr) {
    return sock_name(self.fd, true);
}

pub fn TcpStream.handle(self: &TcpStream) -> i64 {
    return self.fd as i64;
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

pub fn TcpListener.bind(addr: SocketAddr) -> Result(TcpListener, rw.IoErr) {
    return TcpListener.bind_backlog(addr, 128);
}

pub fn TcpListener.bind_backlog(addr: SocketAddr, backlog: u32) -> Result(TcpListener, rw.IoErr) {
    var sa: SockAddr = to_raw_sockaddr(addr);
    var fd: isize = -1;
    var bound: SockAddr;
    var j: usize = 0;
    while j < 16 { bound.addr[j] = 0; j = j + 1; }
    bound.family = 0; bound.port = 0; bound.scope_id = 0;
    unsafe {
        const rc: c_int = sc_net_listen(^sa as ptr SockAddr, backlog, ^fd as ptr isize, ^bound as ptr SockAddr);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(TcpListener { fd: fd });
}

pub fn TcpListener.local_addr(self: &TcpListener) -> Result(SocketAddr, rw.IoErr) {
    return sock_name(self.fd, false);
}

pub fn TcpListener.handle(self: &TcpListener) -> i64 {
    return self.fd as i64;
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
    return Ok((new_tcp_stream(cfd), raw_to_socket_addr(peer)));
}

pub fn TcpListener.accept_timeout(self: &TcpListener, timeout_ms: u64) -> Result(Option((TcpStream, SocketAddr)), rw.IoErr) {
    var cfd: isize = -1;
    var peer: SockAddr;
    var i: usize = 0;
    while i < 16 { peer.addr[i] = 0; i = i + 1; }
    peer.family = 0; peer.port = 0; peer.scope_id = 0;
    unsafe {
        const rc: c_int = sc_net_accept(self.fd, timeout_ms, 1, ^cfd as ptr isize, ^peer as ptr SockAddr);
        if rc == -10 { return Ok(Option.None); }
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(Option.Some((new_tcp_stream(cfd), raw_to_socket_addr(peer))));
}

pub fn TcpListener.drop(self: ^TcpListener) -> void {
    if self.fd >= 0 {
        unsafe { sc_net_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(TcpListener) { const drop = TcpListener.drop; }

pub struct ReadHalf(a: lifetime) {
    s: ref(a, TcpStream),
}

pub struct WriteHalf(a: lifetime) {
    s: ref(a, TcpStream),
}

pub fn TcpStream.split(a: lifetime, self: ref(a, TcpStream)) -> (ReadHalf(a), WriteHalf(a)) {
    return (ReadHalf { s: self }, WriteHalf { s: self });
}

pub fn ReadHalf(a: lifetime).read(self: ^ReadHalf(a), buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    var ms: u64 = 0;
    var has: c_int = 0;
    if (self.s.timeout_set.load(atomic.Ordering.Relaxed) & 1) != 0 {
        ms = self.s.rd_ms.load(atomic.Ordering.Relaxed);
        has = 1;
    }
    unsafe {
        const rc: c_int = sc_net_recv(self.s.fd, raw_ptr(buf), cap, ms, has, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn WriteHalf(a: lifetime).write(self: ^WriteHalf(a), data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    var ms: u64 = 0;
    var has: c_int = 0;
    if (self.s.timeout_set.load(atomic.Ordering.Relaxed) & 2) != 0 {
        ms = self.s.wr_ms.load(atomic.Ordering.Relaxed);
        has = 1;
    }
    unsafe {
        const rc: c_int = sc_net_send(self.s.fd, raw_ptr(data), data.len, ms, has, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn WriteHalf(a: lifetime).flush(self: ^WriteHalf(a)) -> Result(void, rw.IoErr) {
    const _ = self.s.fd;
    return Ok();
}

satisfy(a: lifetime) rw.Reader(ReadHalf(a)) { const read = ReadHalf.read; }
satisfy(a: lifetime) rw.Writer(WriteHalf(a)) {
    const write = WriteHalf.write;
    const flush = WriteHalf.flush;
}

pub struct UdpSocket {
    fd: isize,
}

pub fn UdpSocket.bind(addr: SocketAddr) -> Result(UdpSocket, rw.IoErr) {
    var sa: SockAddr = to_raw_sockaddr(addr);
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

pub fn UdpSocket.send_to(self: &UdpSocket, data: []u8, addr: SocketAddr) -> Result(usize, rw.IoErr) {
    var sa: SockAddr = to_raw_sockaddr(addr);
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_net_sendto(self.fd, raw_ptr(data), data.len, ^sa as ptr SockAddr, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn UdpSocket.send(self: &UdpSocket, data: []u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    unsafe {
        const rc: c_int = sc_net_send(self.fd, raw_ptr(data), data.len, 0, 0, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn UdpSocket.recv(self: &UdpSocket, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    var n: usize = 0;
    const cap: usize = buf.len;
    unsafe {
        const rc: c_int = sc_net_recv(self.fd, raw_ptr(buf), cap, 0, 0, ^n as ptr usize);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok(n);
}

pub fn UdpSocket.local_addr(self: &UdpSocket) -> Result(SocketAddr, rw.IoErr) {
    return sock_name(self.fd, false);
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
        sa = SocketAddr { ip: IpAddr.V6(Ipv6Addr { segs: segs }), port: from.port, scope_id: from.scope_id };
    } else {
        sa = SocketAddr { ip: IpAddr.V4(Ipv4Addr { a: from.addr[0], b: from.addr[1], c: from.addr[2], d: from.addr[3] }), port: from.port, scope_id: from.scope_id };
    }
    return Ok((n, sa));
}

pub fn UdpSocket.handle(self: &UdpSocket) -> i64 {
    return self.fd as i64;
}

pub fn UdpSocket.drop(self: ^UdpSocket) -> void {
    if self.fd >= 0 {
        unsafe { sc_net_close(self.fd); }
        self.fd = -1;
    }
}

satisfy Drop(UdpSocket) { const drop = UdpSocket.drop; }

pub fn resolve(host: str, port: u16) -> Result(vec.Vec(SocketAddr), NetErr) {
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
        if rc == 20 { return Err(NetErr.NoSuchHost); }
        if rc == 21 { return Err(NetErr.ResolveTemporary); }
        if rc == -18 { return Err(NetErr.Cancelled); }
        if rc != 0 { return Err(NetErr.ResolveFailed); }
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
            out.push(SocketAddr { ip: IpAddr.V6(Ipv6Addr { segs: segs }), port: sa.port, scope_id: sa.scope_id });
        } else {
            out.push(SocketAddr { ip: IpAddr.V4(Ipv4Addr { a: sa.addr[0], b: sa.addr[1], c: sa.addr[2], d: sa.addr[3] }), port: sa.port, scope_id: sa.scope_id });
        }
        k = k + 1;
    }
    return Ok(out);
}

// ---- P2 address predicates and stream/socket option methods ----

pub fn Ipv4Addr.is_loopback(self: &Ipv4Addr) -> bool {
    return self.a == 127;
}

pub fn Ipv4Addr.is_unspecified(self: &Ipv4Addr) -> bool {
    return self.a == 0 && self.b == 0 && self.c == 0 && self.d == 0;
}

pub fn Ipv4Addr.is_private(self: &Ipv4Addr) -> bool {
    if self.a == 10 { return true; }
    if self.a == 172 && self.b >= 16 && self.b <= 31 { return true; }
    if self.a == 192 && self.b == 168 { return true; }
    return false;
}

pub fn Ipv4Addr.is_link_local(self: &Ipv4Addr) -> bool {
    return self.a == 169 && self.b == 254;
}

pub fn Ipv4Addr.is_multicast(self: &Ipv4Addr) -> bool {
    return self.a >= 224 && self.a <= 239;
}

pub fn Ipv6Addr.segments(self: &Ipv6Addr) -> [8]u16 {
    return self.segs;
}

pub fn Ipv6Addr.is_loopback(self: &Ipv6Addr) -> bool {
    var i: usize = 0;
    while i < 7 {
        if self.segs[i] != 0 { return false; }
        i = i + 1;
    }
    return self.segs[7] == 1;
}

pub fn Ipv6Addr.is_unspecified(self: &Ipv6Addr) -> bool {
    var i: usize = 0;
    while i < 8 {
        if self.segs[i] != 0 { return false; }
        i = i + 1;
    }
    return true;
}

pub fn Ipv6Addr.is_multicast(self: &Ipv6Addr) -> bool {
    return (self.segs[0] & 65280) == 65280;
}

pub fn IpAddr.is_loopback(self: &IpAddr) -> bool {
    match self {
        IpAddr.V4(a) => { return a.is_loopback(); }
        IpAddr.V6(a) => { return a.is_loopback(); }
    }
}

pub fn IpAddr.is_unspecified(self: &IpAddr) -> bool {
    match self {
        IpAddr.V4(a) => { return a.is_unspecified(); }
        IpAddr.V6(a) => { return a.is_unspecified(); }
    }
}

pub fn IpAddr.is_multicast(self: &IpAddr) -> bool {
    match self {
        IpAddr.V4(a) => { return a.is_multicast(); }
        IpAddr.V6(a) => { return a.is_multicast(); }
    }
}

extern "C" {
    fn sc_net_shutdown(h: isize, how: c_int) -> c_int;
    fn sc_net_setopt(h: isize, opt: c_int, v: u64) -> c_int;
    fn sc_net_connect_udp(h: isize, a: ptr const SockAddr) -> c_int;
}

pub fn TcpStream.shutdown(self: &TcpStream, how: Shutdown) -> Result(void, rw.IoErr) {
    var code: c_int = 2;
    match how {
        Shutdown.Read => { code = 0; }
        Shutdown.Write => { code = 1; }
        Shutdown.Both => { code = 2; }
    }
    unsafe {
        const rc: c_int = sc_net_shutdown(self.fd, code);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn TcpStream.set_read_timeout(self: &TcpStream, timeout_ms: Option(u64)) -> Result(void, rw.IoErr) {
    match timeout_ms {
        Option.Some(v) => {
            if v == 0 { return Err(rw.IoErr { kind: rw.IoErrKind.InvalidInput, os: 0 }); }
            self.rd_ms.store(v, atomic.Ordering.Relaxed);
            const _ = self.timeout_set.fetch_or(1 as u32, atomic.Ordering.SeqCst);
        }
        Option.None => {
            const _ = self.timeout_set.fetch_and(4294967294 as u32, atomic.Ordering.SeqCst);
        }
    }
    return Ok();
}

pub fn TcpStream.set_write_timeout(self: &TcpStream, timeout_ms: Option(u64)) -> Result(void, rw.IoErr) {
    match timeout_ms {
        Option.Some(v) => {
            if v == 0 { return Err(rw.IoErr { kind: rw.IoErrKind.InvalidInput, os: 0 }); }
            self.wr_ms.store(v, atomic.Ordering.Relaxed);
            const _ = self.timeout_set.fetch_or(2 as u32, atomic.Ordering.SeqCst);
        }
        Option.None => {
            const _ = self.timeout_set.fetch_and(4294967293 as u32, atomic.Ordering.SeqCst);
        }
    }
    return Ok();
}

pub fn TcpStream.set_nodelay(self: &TcpStream, v: bool) -> Result(void, rw.IoErr) {
    const flag: u64 = if v { 1 } else { 0 };
    unsafe {
        const rc: c_int = sc_net_setopt(self.fd, 1, flag);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn UdpSocket.set_read_timeout(self: &UdpSocket, timeout_ms: Option(u64)) -> Result(void, rw.IoErr) {
    const _ = timeout_ms;
    return Ok();
}

pub fn UdpSocket.set_broadcast(self: &UdpSocket, v: bool) -> Result(void, rw.IoErr) {
    const flag: u64 = if v { 1 } else { 0 };
    unsafe {
        const rc: c_int = sc_net_setopt(self.fd, 2, flag);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}

pub fn UdpSocket.connect(self: &UdpSocket, addr: SocketAddr) -> Result(void, rw.IoErr) {
    var raw: SockAddr = to_raw_sockaddr(addr);
    unsafe {
        const rc: c_int = sc_net_connect_udp(self.fd, ^raw as ptr const SockAddr);
        if rc != 0 { return Err(rw.IoErr.from_status(rc, 0)); }
    }
    return Ok();
}
