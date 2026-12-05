# std/net: IP addresses, TCP and UDP sockets, name resolution

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 2 (Q171; `resolve` and `to_string` allocate). The address types and their parsing and formatting are pure and allocation-free; only sockets and `resolve` are binding-backed items (OS family `sc_net_*`, `spec/bindings.md` §3; §9, L-net-7). Importing the module is never E214, using a socket or `resolve` without the OS binding is E214 at the call
Anchor: `spec/concurrency.md` §4 and §7 (cancellation of blocking operations inside `scope`; binding model) are normative for the cancellation points below
Depends on: `std/rw` (`Reader`, `Writer`, `IoErr`, Q171), `std/os` (binding contract `spec/bindings.md` §3), `std/atomic` (`Atomic`, Q170), `std/str` (`String`), `std/vec` (`Vec`), `std/target`
Replaces: POSIX/Winsock sockets (`socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`, `sendto`, `recvfrom`, `shutdown`, `getaddrinfo`, `inet_pton`, `inet_ntop`)

## 2. Purpose and scope

`std/net` provides IPv4/IPv6 addresses (`IpAddr`, `SocketAddr`) with parsing and formatting, blocking TCP (`TcpListener`, `TcpStream`), UDP (`UdpSocket`) and host-name resolution. **Every blocking operation is cancellation-aware inside a `scope`** (`spec/concurrency.md` §4): a task blocked in `accept`, `connect`, `read`, `write`, `recv_from`, `send_to` or `resolve` wakes with an `Err` of kind `Cancelled` when its scope is cancelled or times out. This is the intended way to write servers: one task per connection, owned by one `scope`, cancelled together.

Not in scope: TLS, HTTP, WebSocket, Unix-domain sockets, raw sockets, multicast group management, socket options beyond §6.6, non-blocking/event-loop APIs (`select` of the language waits on channels only, L-net-3), proxy support, DNS record queries beyond address lookup.

## 3. Import

```
use net = include(std/net.sc);
```

In scope under `net`: the address types and their functions, `TcpListener`, `TcpStream`, `ReadHalf`, `WriteHalf`, `UdpSocket`, `Shutdown`, `NetErr`, `resolve`. A name whose capability is absent (`HAS_NET`, `std/os` §9.3) is not declared; the address types are declared on every target (they need no binding), so `net.IpAddr.parse` works on a freestanding target and `net.TcpStream` does not (E200).

## 4. Types

```
pub struct Ipv4Addr { pub octets: [4]u8 }
pub struct Ipv6Addr { pub octets: [16]u8 }
pub enum IpAddr { V4(Ipv4Addr), V6(Ipv6Addr) }
pub struct SocketAddr { pub ip: IpAddr, pub port: u16, pub scope_id: u32 }
pub enum Shutdown { Read, Write, Both }
pub enum NetErr { AddrSyntax(usize), NoSuchHost, ResolveTemporary, ResolveFailed, Cancelled }
pub struct TcpListener { h: isize }
pub struct TcpStream { h: isize, rd_ms: Atomic(u64), wr_ms: Atomic(u64) }
pub struct ReadHalf(a: lifetime)  { s: ref(a, TcpStream) }
pub struct WriteHalf(a: lifetime) { s: ref(a, TcpStream) }
pub struct UdpSocket { h: isize }
pub const LOCALHOST_V4: IpAddr = IpAddr.V4(Ipv4Addr { octets: [127, 0, 0, 1] });
pub const UNSPECIFIED_V4: IpAddr = IpAddr.V4(Ipv4Addr { octets: [..] });
pub const LOCALHOST_V6: IpAddr = IpAddr.V6(Ipv6Addr { octets: [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1] });
```

- Address types: plain structs and enums of integers, `Copy`, `Zeroable` (all-zero is `0.0.0.0` / `::` / `0.0.0.0:0`), `Send`, `Sync`, not GC-carrying, C layout in field order (`octets` is the wire order; `port` is host order and the binding converts). `PartialEq`, `Eq`, `PartialOrd`, `Ord` (lexicographic on family, octets, port, scope), `Hash` and `Format` are satisfied in this unit; `scope_id` is the IPv6 zone index, `0` for IPv4 and unscoped addresses.
- `NetErr`: plain `Copy` enum (an offset or nothing), `Send`, `Sync`, allocation-free; satisfies `Error` (`spec/errors.md` §3).
- `TcpListener`, `TcpStream`, `UdpSocket`: owners of one socket handle; `Drop` closes it (errors ignored; a close is not graceful, queued data still drains in the background under the OS's linger rules). Not `Copy`, not `Zeroable`. `Send` **and `Sync`**: every operation takes `&` or is socket-level thread-safe, so `ref(s, TcpListener)` can be shared by tasks of one `scope` (several tasks may `accept` on one listener; several may `recv_from` on one `UdpSocket`). `TcpStream` reads and writes need `^TcpStream` (the borrow checker keeps one reader/writer at a time), or `split` (below). Not GC-carrying. A `gc(TcpStream)` is E013.
- `TcpStream.rd_ms`/`wr_ms`/`set`: the configured timeouts, `Atomic(u64)` (`spec/concurrency.md` §5.3), plus an `Atomic(u32)` bit set saying which of the two are present (bit 0 read, bit 1 write), so `set_*_timeout(&self)` works from any task. No value of `rd_ms` or `wr_ms` means "no timeout": absence is the cleared bit, never `0` or `u64::MAX` (Q173). They are the only reason the struct is larger than a handle; layout: `struct { ptrdiff_t h; sc_atomic64_t rd_ms, wr_ms; sc_atomic32_t set; }`.
- `ReadHalf(a)`/`WriteHalf(a)`: the two directions of one `TcpStream`, each holding a shared borrow `ref(a, TcpStream)`, `Send` (the stream is `Sync`), not `Copy`, not owners (dropping does nothing). They exist so that one task can read while another writes.

## 5. Requirements

```
satisfy Reader(TcpStream)  { const read = TcpStream.read; }
satisfy Writer(TcpStream)  { const write = TcpStream.write; const flush = TcpStream.flush; }
satisfy(a: lifetime) Reader(ReadHalf(a))  { const read = ReadHalf.read; }
satisfy(a: lifetime) Writer(WriteHalf(a)) { const write = WriteHalf.write; const flush = WriteHalf.flush; }
```

Operation shapes come from `std/rw` (`rw.md` §Requirements; see `std/fs` §5). `UdpSocket` is not a stream and satisfies neither. `Error` is satisfied for `NetErr`.

## 6. Functions and methods

All fallible operations other than address parsing and `resolve` return `IoErr` (`std/rw`, field `kind`) classified as in `std/fs` §7; the kinds used here are `NotFound`, `PermissionDenied`, `AlreadyExists`, `InvalidInput`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset`, `BrokenPipe`, `TimedOut`, `WouldBlock` (never produced: all operations block), `Interrupted` (never produced: retried inside), `Cancelled`, `Unsupported`, `OutOfMemory`, `Other`. Cancellation points follow `std/os` §9.2: flag checked at entry, then wait on the socket and the task's wake object, no progress discarded. Outside a `scope` nothing returns `Cancelled`. A **timeout** is a `u64` in milliseconds (duration literals such as `5s` work directly, `spec/language.md` §5; pass a `Duration` as `d.as_ms_ceil()`); expiry is `Err` of kind `TimedOut` (or `Ok(None)` for the `_timeout` accept). No operation delivers `SIGPIPE`.

### 6.1 Addresses (pure, no OS)

```
pub fn Ipv4Addr.new(a: u8, b: u8, c: u8, d: u8) -> Ipv4Addr;
pub fn Ipv4Addr.parse(s: str) -> Ipv4Addr or NetErr;
pub fn Ipv4Addr.to_string(self: &Ipv4Addr) -> String;
pub fn Ipv4Addr.is_loopback(self: &Ipv4Addr) -> bool;
pub fn Ipv4Addr.is_unspecified(self: &Ipv4Addr) -> bool;
pub fn Ipv4Addr.is_private(self: &Ipv4Addr) -> bool;
pub fn Ipv4Addr.is_link_local(self: &Ipv4Addr) -> bool;
pub fn Ipv4Addr.is_multicast(self: &Ipv4Addr) -> bool;
pub fn Ipv6Addr.from_segments(s: [8]u16) -> Ipv6Addr;
pub fn Ipv6Addr.segments(self: &Ipv6Addr) -> [8]u16;
pub fn Ipv6Addr.parse(s: str) -> Ipv6Addr or NetErr;
pub fn Ipv6Addr.to_string(self: &Ipv6Addr) -> String;
pub fn Ipv6Addr.to_ipv4_mapped(self: &Ipv6Addr) -> Option(Ipv4Addr);
pub fn Ipv6Addr.is_loopback(self: &Ipv6Addr) -> bool;
pub fn Ipv6Addr.is_unspecified(self: &Ipv6Addr) -> bool;
pub fn Ipv6Addr.is_multicast(self: &Ipv6Addr) -> bool;
pub fn IpAddr.parse(s: str) -> IpAddr or NetErr;
pub fn IpAddr.to_string(self: &IpAddr) -> String;
pub fn IpAddr.is_loopback(self: &IpAddr) -> bool;
pub fn IpAddr.is_unspecified(self: &IpAddr) -> bool;
pub fn IpAddr.is_multicast(self: &IpAddr) -> bool;
pub fn SocketAddr.new(ip: IpAddr, port: u16) -> SocketAddr;
pub fn SocketAddr.parse(s: str) -> SocketAddr or NetErr;
pub fn SocketAddr.to_string(self: &SocketAddr) -> String;
```

- `Ipv4Addr.parse` accepts exactly four decimal fields `0..=255` separated by `.`; **no leading zeros** (`"010"` is rejected: C `inet_aton` reads it as octal, which is a classic source of address confusion), no hexadecimal, no short forms (`"127.1"`), no whitespace. `Ipv6Addr.parse` accepts the RFC 4291 text forms: up to eight groups of 1-4 hex digits (either case), at most one `::`, an optional trailing embedded dotted quad (`::ffff:1.2.3.4`), and no zone or brackets. `IpAddr.parse` tries `V4` when the text contains no `:`, else `V6`.
- `SocketAddr.parse` accepts `1.2.3.4:80` and `[v6]:80` with an optional numeric zone `[fe80::1%3]:80` (the zone is the decimal `scope_id`; interface names are not resolved here); the port is decimal `0..=65535`, mandatory. `Err(AddrSyntax(pos))` gives the byte offset of the first violation. Hostnames are **not** accepted (that would hide a blocking lookup); `resolve` does that.
- `to_string` is the canonical form: IPv4 dotted decimal; IPv6 lowercase hex with the longest run (length at least two) of zero groups replaced by `::` (the first on a tie, RFC 5952), IPv4-mapped addresses printed as `::ffff:a.b.c.d`; a `SocketAddr` brackets IPv6 and appends `%scope_id` when nonzero. `parse(to_string(x)) == x` for every valid `x`. Allocates one `String` (traps on out-of-memory); everything else is O(1) or O(length) with no allocation.
- `is_private` is RFC 1918 (`10/8`, `172.16/12`, `192.168/16`); `is_link_local` is `169.254/16`; `is_multicast` is `224/4` and `ff00::/8`; `is_loopback` is `127/8` and `::1`.

### 6.2 Name resolution

```
pub fn resolve(host: str, port: u16) -> Vec(SocketAddr) or NetErr;
```

- Resolves `host` (a name, or an IP literal which needs no lookup) to every address the system returns for stream and datagram use, in the order the system prefers (RFC 6724 sorting where the resolver does it), with `port` filled in. At least one element on success. Hostnames are ASCII (A-labels); internationalised names must be converted by the caller (IDNA is out of scope). `localhost` follows the system.
- Errors: `NoSuchHost` (authoritative "no such name"), `ResolveTemporary` (try again), `ResolveFailed` (any other), `Cancelled`. A host containing a NUL or longer than 253 bytes is `NoSuchHost` (not a trap).
- **Cancellation point, best effort (Q175).** `getaddrinfo` cannot be interrupted, so the binding runs it on a helper thread and waits for that thread **or** the wake object; on cancellation `resolve` returns `Err(Cancelled)` at once and the helper finishes later. Rules:
  - the helper needs a parallel thread binding (`HAS_THREADS`); under `single` (`spec/bindings.md` §2.6) the lookup runs on the calling thread and `resolve` is **not** cancellable, which this documentation states;
  - the number of helper threads running at once is capped by a library constant (4 in v1); a call over the cap waits for a slot, and that wait is a cancellation point (`Err(Cancelled)`);
  - after cancellation the helper never touches the caller's memory: it writes into a binding-owned buffer, which is freed by whichever side finishes last.
  Allocates the vector and the helper; blocking time is the resolver's.

### 6.3 TCP listener

```
pub fn TcpListener.bind(addr: SocketAddr) -> TcpListener or IoErr;
pub fn TcpListener.bind_backlog(addr: SocketAddr, backlog: u32) -> TcpListener or IoErr;
pub fn TcpListener.local_addr(self: &TcpListener) -> SocketAddr or IoErr;
pub fn TcpListener.accept(self: &TcpListener) -> (TcpStream, SocketAddr) or IoErr;
pub fn TcpListener.accept_timeout(self: &TcpListener, timeout_ms: u64) -> Option((TcpStream, SocketAddr)) or IoErr;
```

- `bind` creates, binds and starts listening (backlog 128 for `bind`). On POSIX it sets `SO_REUSEADDR` (restart without `TIME_WAIT` trouble); on Windows it sets `SO_EXCLUSIVEADDRUSE` instead (the Windows meaning of `SO_REUSEADDR` allows port hijacking). An IPv6 listener sets `IPV6_V6ONLY` **on** explicitly, so behaviour is the same on every platform: to accept both families, bind two listeners (L-net-2). Port `0` asks the system for a free port; `local_addr` reports it. Errors: `AddrInUse`, `AddrNotAvailable`, `PermissionDenied` (privileged port). Not a cancellation point.
- `accept` blocks until a connection arrives and returns the new stream and the peer address. A cancellation point. The new stream has Nagle enabled and no timeouts. `accept_timeout` returns `Ok(None)` on expiry; `accept_timeout(0)` polls once. **Timeouts (Q173):** a `timeout_ms` of `0` means poll and never means "forever", no value (`u64::MAX` included) is advertised as infinite, and waiting without a limit is the separate operation `accept`; a `Duration` is converted with `as_ms_ceil()`, which rounds up and saturates (`std/time` §Timeout convention).
- A `TcpListener` is `Sync`: a pool of acceptor tasks may call `accept` on one `ref(s, TcpListener)`; the OS hands each connection to exactly one.

### 6.4 TCP stream

```
pub fn TcpStream.connect(addr: SocketAddr) -> TcpStream or IoErr;
pub fn TcpStream.connect_timeout(addr: SocketAddr, timeout_ms: u64) -> TcpStream or IoErr;
pub fn TcpStream.connect_host(host: str, port: u16) -> TcpStream or IoErr;
pub fn TcpStream.read(self: ^TcpStream, buf: ^[]u8) -> usize or IoErr;
pub fn TcpStream.write(self: ^TcpStream, data: []u8) -> usize or IoErr;
pub fn TcpStream.flush(self: ^TcpStream) -> void or IoErr;
pub fn TcpStream.shutdown(self: &TcpStream, how: Shutdown) -> void or IoErr;
pub fn TcpStream.peer_addr(self: &TcpStream) -> SocketAddr or IoErr;
pub fn TcpStream.local_addr(self: &TcpStream) -> SocketAddr or IoErr;
pub fn TcpStream.split(a: lifetime, self: mut(a, TcpStream)) -> (ReadHalf(a), WriteHalf(a));
pub fn ReadHalf(a: lifetime).read(self: ^ReadHalf(a), buf: ^[]u8) -> usize or IoErr;
pub fn WriteHalf(a: lifetime).write(self: ^WriteHalf(a), data: []u8) -> usize or IoErr;
pub fn WriteHalf(a: lifetime).flush(self: ^WriteHalf(a)) -> void or IoErr;
```

- `connect` blocks until established or failed (`ConnectionRefused`, `TimedOut` as reported by the OS, `AddrNotAvailable`, unreachable networks map to `Other` with the raw code kept). A **cancellation point**: on cancellation the half-open socket is closed and `Err(Cancelled)` returned. `connect_timeout` bounds the wait (`TimedOut`). `connect_host` resolves with `resolve` and tries each address in order until one connects (error of the last attempt is returned; resolution failures become `NotFound`/`Other`, since `IoErr` is the one error type of the function); cancellation applies to the whole sequence.
- `read` returns `Ok(0)` only at an orderly end of stream (peer closed its sending side) or when `buf.len == 0`. A short count is normal. `write` returns the number of bytes accepted by the kernel (may be less than `data.len`); `rw.write_all` loops. A reset by peer is `ConnectionReset`, a write after the peer closed is `BrokenPipe`. `flush` is a no-op (no user-space buffer; use `BufWriter` of `std/io` to batch). All three are **cancellation points** and honour the configured timeouts (below), `TimedOut` on expiry; a timeout leaves the stream usable.
- `shutdown` half-closes: `Write` sends FIN after queued data (what a client does to say "no more requests"). Not a cancellation point.
- `split` takes the exclusive borrow of the stream for lifetime `a` and returns two halves that share it by `ref(a, TcpStream)`: a reader task and a writer task of one `scope` may run in parallel; the original stream is unusable while the halves live (E001). `ReadHalf.read` and `WriteHalf.write` have the semantics of the stream operations.

### 6.5 UDP

```
pub fn UdpSocket.bind(addr: SocketAddr) -> UdpSocket or IoErr;
pub fn UdpSocket.connect(self: &UdpSocket, addr: SocketAddr) -> void or IoErr;
pub fn UdpSocket.send_to(self: &UdpSocket, data: []u8, addr: SocketAddr) -> usize or IoErr;
pub fn UdpSocket.recv_from(self: &UdpSocket, buf: ^[]u8) -> (usize, SocketAddr) or IoErr;
pub fn UdpSocket.send(self: &UdpSocket, data: []u8) -> usize or IoErr;
pub fn UdpSocket.recv(self: &UdpSocket, buf: ^[]u8) -> usize or IoErr;
pub fn UdpSocket.local_addr(self: &UdpSocket) -> SocketAddr or IoErr;
pub fn UdpSocket.set_broadcast(self: &UdpSocket, v: bool) -> void or IoErr;
pub fn UdpSocket.set_read_timeout(self: &UdpSocket, timeout_ms: Option(u64)) -> void or IoErr;
```

- Datagram semantics: each `send_to`/`send` sends exactly one datagram and returns `data.len` or fails (a datagram larger than the path allows is `InvalidInput`); each `recv_from`/`recv` receives exactly one datagram. A datagram longer than `buf` is **truncated silently** to `buf.len` (the excess is lost): the binding normalises Winsock's `WSAEMSGSIZE` to this. `recv_from` returns the byte count and the sender.
- `connect` fixes the default peer and filters incoming datagrams to that peer; `send`/`recv` without a prior `connect` are `InvalidInput`. All take `&UdpSocket` (a datagram operation is atomic), so tasks share one socket. `recv_from`, `recv`, `send_to`, `send` are **cancellation points**; `recv`/`recv_from` honour the read timeout (`TimedOut`).
- `bind` to port 0 chooses a free port. IPv6 sockets set `IPV6_V6ONLY` as in §6.3.

### 6.6 Timeouts and options

```
pub fn TcpStream.set_read_timeout(self: &TcpStream, timeout_ms: Option(u64)) -> void or IoErr;
pub fn TcpStream.set_write_timeout(self: &TcpStream, timeout_ms: Option(u64)) -> void or IoErr;
pub fn TcpStream.set_nodelay(self: &TcpStream, v: bool) -> void or IoErr;
```

`Some(0)` is `InvalidInput` (a zero timeout would mean "poll", which `accept_timeout` expresses more clearly; and a `Duration` is converted explicitly with `d.as_ms_ceil()`, `std/time` §Timeout convention). A timeout applies to each `read`/`write` call separately, not to the sum of a loop. Setting an option is atomic and not a cancellation point. No other socket options are exposed in v1 (L-net-5).

## 7. Errors

`NetErr { AddrSyntax(usize), NoSuchHost, ResolveTemporary, ResolveFailed, Cancelled }` covers parsing and `resolve`; its `message` returns a `str(static)`. All socket operations return `IoErr`, so streams compose with the rest of `std/io` (`BufReader(TcpStream)`, `?` against `read_file`) and the unit of `IoErr` is `std/rw`. No `ErrFrom` is provided between the two: `ErrFrom(IoErr, NetErr)` could only be written in `std/rw`'s unit under the orphan rule (`spec/rules.md` H.3), and `NetErr` contains no `IoErr`; applications wrap both in their own error enum (`spec/errors.md` §2.3) (L-net-6). **(new)** For code whose error type is `IoErr` and that calls `resolve` or parses an address, `pub fn NetErr.to_io(self: NetErr) -> IoErr` converts explicitly (`or else (e) { return Err(e.to_io()); }`): `AddrSyntax` to `InvalidInput`, `NoSuchHost` to `NotFound`, `ResolveTemporary` and `ResolveFailed` to `Other`, `Cancelled` to `Cancelled`, with `os == 0`; this is the same mapping `connect_host` applies to its resolution failures (§6.4). Diagnostics: E200 for a socket type when a selected OS binding has `HAS_NET` false (the items are absent); E214 at the call when no OS binding is selected (freestanding); E001 for using a `TcpStream` while a `ReadHalf`/`WriteHalf` from `split` is live; E304 for capturing a non-`Send` value in a connection task (`&TcpStream` itself is shareable: `Sync`); E300 for passing a hostname where a `SocketAddr` is expected (call `resolve`).

## 8. Safety

All public functions are safe. `unsafe` surface: `TcpStream.from_raw(h: isize) -> TcpStream`, `TcpListener.from_raw`, `UdpSocket.from_raw` (`unsafe`): the caller asserts the handle is an open socket of the right type, owned by nobody else. Invariants relied on: a handle is closed exactly once (`Drop`); the binding retains neither `buf` nor `data` after return, nor a pointer into `SocketAddr` (the C `sc_sockaddr` is copied); the helper thread of `resolve` owns its buffers; every operation on a shared `&Socket` is thread-safe at the OS level (concurrent `send`/`recv` on one socket handle from different threads is defined by POSIX and Winsock). `Send`/`Sync` of the socket types are structural: integer handle and `Atomic` fields, so no `unsafe satisfy` is needed. `split`'s halves use only `&TcpStream` operations (internally `unsafe`-free).

## 9. C lowering and platform

Address types, parsing and formatting: pure C99, no `<arpa/inet.h>`, no `inet_pton`/`inet_ntop` (locale- and platform-dependent). Sockets and `resolve`: the `posix` or `windows` OS binding (`std/os` §9.2) with `HAS_NET`; C99 has no sockets. With no OS binding selected (freestanding) the socket types and `resolve` stay declared and a use is E214 at the call (`spec/bindings.md` §1.4, §1.5); only a selected binding with `HAS_NET` false (such as `stdc`) makes them absent (E200). On Windows the binding calls `WSAStartup` once, lazily and thread-safely, on first use; the generated code never includes `<sys/socket.h>`, `<winsock2.h>` or `<netdb.h>`. All sockets are put in non-blocking mode inside the binding; "blocking" is the binding's wait for readiness **and** the task wake object, which is what makes every call cancellable and timeout-aware with one mechanism. `MSG_NOSIGNAL` (Linux), `SO_NOSIGPIPE` (macOS/BSD) keep `SIGPIPE` away.

```
typedef struct { int family; uint8_t addr[16]; uint16_t port; uint32_t scope; } sc_sockaddr;   // family SC_AF_INET | SC_AF_INET6
int sc_net_listen(const sc_sockaddr *a, unsigned backlog, sc_handle_t *h, sc_sockaddr *bound);
int sc_net_accept(sc_handle_t h, uint64_t timeout_ms, int has_timeout, sc_handle_t *out, sc_sockaddr *peer);
int sc_net_connect(const sc_sockaddr *a, uint64_t timeout_ms, int has_timeout, sc_handle_t *out);
int sc_net_recv(sc_handle_t h, void *buf, size_t n, uint64_t timeout_ms, int has_timeout, size_t *got);
int sc_net_send(sc_handle_t h, const void *buf, size_t n, uint64_t timeout_ms, int has_timeout, size_t *sent);
int sc_net_udp_bind(const sc_sockaddr *a, sc_handle_t *h, sc_sockaddr *bound);
int sc_net_recvfrom(sc_handle_t h, void *buf, size_t n, uint64_t timeout_ms, int has_timeout, size_t *got, sc_sockaddr *from);
int sc_net_sendto(sc_handle_t h, const void *buf, size_t n, const sc_sockaddr *to, size_t *sent);
int sc_net_shutdown(sc_handle_t h, int how);        int sc_net_close(sc_handle_t h);
int sc_net_sockname(sc_handle_t h, sc_sockaddr *a); int sc_net_peername(sc_handle_t h, sc_sockaddr *a);
int sc_net_setopt(sc_handle_t h, int opt, uint64_t v);   // SC_OPT_NODELAY, SC_OPT_BROADCAST
int sc_net_connect_udp(sc_handle_t h, const sc_sockaddr *a);
int sc_net_resolve(const uint8_t *host, size_t n, uint16_t port, sc_sockaddr *out, size_t cap, size_t *count);
```

Each returns `SC_OK` or a negative `-SC_E_*` (`std/os` §9.2), `SC_E_CANCELLED` and `SC_E_TIMEDOUT` where documented; `sc_net_resolve` returns `SC_NET_NOHOST`/`SC_NET_AGAIN`/`SC_NET_FAIL` extra codes, and the buffer protocol of `std/os` (`count` may exceed `cap`; the wrapper retries). Timeouts passed to the binding are the configured `rd_ms`/`wr_ms` read from the `Atomic` fields at call time. With the `single` thread binding (`spec/concurrency.md` §7.6) a blocking socket call that only another task could satisfy (accepting with no client in the same program) waits on the OS, not on a task, so it still blocks the whole process; the build report names this.

## 10. Examples

```
use net = include(std/net.sc);
use rw = include(std/rw.sc);

fn echo(var s: net.TcpStream) -> void or rw.IoErr {
    var buf: [1024]u8;
    while true {
        const n = s.read(^buf[..])?;                // Err(Cancelled) when the scope is cancelled
        if n == 0 { break; }
        rw.write_all(net.TcpStream, ^s, &buf[0..n])?;
    }
    return Ok();
}

fn serve(l: &net.TcpListener) -> void or rw.IoErr {
    scope timeout(60s) {
        while true {
            const (conn, peer) = l.accept()?;       // cancellation point
            start echo(conn);                        // one task per connection; a failure cancels the scope
        }
    }?;
    return Ok();
}

fn main() -> i32 {
    const addr = net.SocketAddr.parse("127.0.0.1:0") or else (e) { return 2; };
    const l = net.TcpListener.bind(addr) or else (e) { return 1; };
    serve(&l) or else (e) { return 1; };
    return 0;
}
```

## 11. Open questions

- **L-net-1** `IoErrKind` lacked `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused`, `ConnectionReset`, `TimedOut`. Resolved in consistency pass: added to `rw.md` (`std/os` L-os-6); the only socket errors without a portable kind (for example an unreachable network) stay `Other` with the raw code in `IoErr.os`. Fallback if the kinds were refused: `std/net` would need its own `SockErr`, and the `ErrFrom` direction problem (orphan rule) would arise.
- **L-net-2** **Resolved (group C):** IPv6 `V6ONLY` on; `ListenOpts` and `bind_with` later. IPv6 listener dual-stack: `IPV6_V6ONLY` on (this file, portable) vs the OS default (Linux dual-stack, Windows not). A `ListenOpts { v6only: bool, reuse_port: bool, backlog: u32 }` struct and `bind_with(addr, opts)` is the likely extension.
- **L-net-3** I/O in `select`. **Resolved (Q150):** `select` waits on channels only in v1. A task that must wait for "socket readable or channel message" runs one reader task per socket, `spawn`ed, that loops on `read` and sends `Data`/`Eof`/`Failed(IoErr)` events on a channel (it returns `void`; errors are data), and calls `reader.cancel()` before the scope ends (socket reads are cancellable through the wake object, `os.md` §9.2); the pattern and its caveats (only sockets and pipes are wakeable, one OS thread per source) are in `concurrency.md` §5.5. A `TcpStream.into_channel()` is not provided (`start`/`spawn` attach to the lexically innermost scope, and a library function has no scope handle). Readiness arms in `select` are an Annex B item of `language.md`.
- **L-net-4** `resolve` cancellation leaves helper threads running; bound them (a small pool, results discarded) vs a native async resolver per platform. **Resolved (Q175):** helper threads are capped by a library constant (4 in v1), a call over the cap waits for a slot in a cancellable wait, the helper writes into a binding-owned buffer, and under `single` `resolve` is not cancellable (§6.2).
- **L-net-5** **Deferred (group C):** more socket options. More options (`SO_RCVBUF`, `SO_KEEPALIVE`, `TCP_KEEPIDLE`, `SO_REUSEPORT`, `TTL`, multicast join/leave): deferred; the `setopt` slot of the binding already takes an option id.
- **L-net-6** `ErrFrom` for `NetErr`. The first draft recommended `satisfy ErrFrom(IoErr, NetErr)` in `std/rw`; that is impossible because `std/net` depends on `std/rw` (the satisfaction would make `std/rw` import `std/net`, an E202 cycle) and no other unit is legal for it (`rules.md` H.3). Resolved in consistency pass: no `ErrFrom` in either direction; `NetErr.to_io` (§7) is the explicit conversion and applications write their own `ErrFrom(AppErr, NetErr)`. Option kept open: give `NetErr` an `Io(IoErr)` variant (then `ErrFrom(NetErr, IoErr)` is legal in `std/net`, place 2, and socket functions could return `NetErr`; rejected here because streams must return `IoErr` to satisfy `Reader`/`Writer`). **Resolved (Q173):** `IoErr` stays the single `?` path across io, fs, os, process and net, and `NetErr` keeps its explicit `to_io()`.
- **L-net-7** Tier: addresses are pure and could be Tier 1 `std/net/addr`. **Resolved (Q171):** no file split; `std/net` is Tier 2 (it allocates), a freestanding networking stack imports it for the address types and parsing, and only the sockets and `resolve` are binding-backed (E214 at the use when the OS binding is not selected).
- **L-net-8** **Deferred (group C):** Unix-domain sockets and a `Listener`/`Stream` requirement pair. Unix-domain sockets and a `Listener`/`Stream` requirement pair (so `serve` works over TCP and Unix sockets): deferred.
