// Runtime test for safe std/net readiness: handle(), local_addr(), timeouts
// and accept_timeout() integrated with std/poll.
use net = include(std/net.sc);
use rw = include(std/rw.sc);
use poll = include(std/poll.sc);
use io = include(std/io.sc);

fn run(c: mut(net.TcpStream), s: mut(net.TcpStream), port: u16) -> i32 {
    const pa: net.SocketAddr = c.peer_addr() or else (e) { const _ = e; return 1; };
    if pa.port != port { return 2; }
    if c.handle() < 0 { return 3; }

    c.set_read_timeout(Option.Some(20 as u64)) or else (e) { const _ = e; return 4; };
    var buf: [8]u8;
    match c.read(^buf[..]) {
        Ok(_) => { return 5; }
        Err(e) => { if e.kind != rw.IoErrKind.TimedOut { return 6; } }
    }
    c.set_read_timeout(Option.None) or else (e) { const _ = e; return 7; };
    c.set_write_timeout(Option.Some(100 as u64)) or else (e) { const _ = e; return 8; };
    c.set_write_timeout(Option.None) or else (e) { const _ = e; return 9; };

    var msg: [3]u8 = [65, 66, 67];
    const nw: usize = s.write(msg[..]) or else (e) { const _ = e; return 10; };
    if nw != 3 { return 11; }
    const nr: usize = c.read(^buf[..]) or else (e) { const _ = e; return 12; };
    if nr != 3 || buf[0] != 65 || buf[2] != 67 { return 13; }

    var p: poll.Poller = poll.Poller.new() or else (e) { const _ = e; return 14; };
    var pfd: poll.PollFd = poll.PollFd { handle: c.handle(), events: 0, revents: 0 };
    p.register(pfd, 7, poll.READABLE) or else (e) { const _ = e; return 15; };
    var msg2: [2]u8 = [68, 69];
    const nw2: usize = s.write(msg2[..]) or else (e) { const _ = e; return 16; };
    if nw2 != 2 { return 17; }
    var evs: [2]poll.PollEvent;
    const ne: usize = p.wait(^evs[..], Option.Some(100 as u64)) or else (e) { const _ = e; return 18; };
    if ne != 1 || evs[0].token != 7 || !evs[0].readable { return 19; }
    const nr2: usize = c.read(^buf[..]) or else (e) { const _ = e; return 20; };
    if nr2 != 2 || buf[0] != 68 { return 21; }
    return 0;
}

fn main() -> i32 {
    var l: net.TcpListener = net.TcpListener.bind(net.SocketAddr.v4(net.Ipv4Addr.localhost(), 0)) or else (e) { const _ = e; return 30; };
    const la: net.SocketAddr = l.local_addr() or else (e) { const _ = e; return 31; };
    const port: u16 = la.port;
    if port == 0 || l.handle() < 0 { return 32; }

    const none: Option((net.TcpStream, net.SocketAddr)) = l.accept_timeout(0) or else (e) { const _ = e; return 33; };
    match none { Option.Some(_) => { return 34; } Option.None => { } }

    var c: net.TcpStream = net.TcpStream.connect(net.SocketAddr.v4(net.Ipv4Addr.localhost(), port)) or else (e) { const _ = e; return 35; };
    const some: Option((net.TcpStream, net.SocketAddr)) = l.accept_timeout(100) or else (e) { const _ = e; return 36; };
    match some {
        Option.Some(p) => { var s = p.0; return run(^c, ^s, port); }
        Option.None => { return 37; }
    }
}
