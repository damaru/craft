// server.sc: accept loop, bounded worker pool, timeouts, metrics, and
// deterministic graceful shutdown using SafeC structured concurrency.
// 100% safe SafeC: no unsafe, no raw pointers, no foreign calls.
use net = include(std/net.sc);
use rw = include(std/rw.sc);
use io = include(std/io.sc);
use os = include(std/os.sc);
use text = include(std/str.sc);
use time = include(std/time.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use chunked = include("http/chunked.sc");
use limits = include("http/limits.sc");
use rtm = include("router.sc");
use cfgm = include("config.sc");
use cw = include("sync_support.sc");
use u = include("http/util.sc");
use mt = include("metrics.sc");
use tr = include("transport.sc");
use dsp = include("dispatch.sc");

pub fn peer_string(sa: &net.SocketAddr) -> text.String {
    var out: text.String = text.String.new();
    match sa.ip {
        net.IpAddr.V4(a) => {
            u.append_u64(^out, a.a as u64);
            out.push_byte(46);
            u.append_u64(^out, a.b as u64);
            out.push_byte(46);
            u.append_u64(^out, a.c as u64);
            out.push_byte(46);
            u.append_u64(^out, a.d as u64);
        }
        net.IpAddr.V6(_) => {
            out.push_str("[::1]");
        }
    }
    out.push_byte(58);
    u.append_u64(^out, sa.port as u64);
    return out;
}

// read_more returns: 1 data read, 0 EOF, -1 timeout, -2 shutdown/cancelled,
// -3 i/o error. The socket read timeout is short (200 ms) so shutdown is
// observed promptly; the request deadline is enforced here.
fn read_more(T: type, stream: mut(T), pending: ^text.String, pos0: time.Instant,
             timeout_ms: u64, shutdown: &cw.FlagU32, metrics: &mt.Metrics) -> i32 where tr.Transport(T) {
    var buf: [4096]u8;
    while true {
        if shutdown.read() != 0 { return -2; }
        if timeout_ms > 0 && pos0.elapsed().as_millis() >= timeout_ms { return -1; }
        match stream.tr_read(^buf[..]) {
            Ok(n) => {
                if n == 0 { return 0; }
                metrics.bytes_in.add(n as u64);
                var i: usize = 0;
                while i < n {
                    pending.push_byte(buf[i]);
                    i = i + 1;
                }
                return 1;
            }
            Err(e) => {
                match e.kind {
                    rw.IoErrKind.Interrupted => { continue; }
                    rw.IoErrKind.TimedOut => { continue; }
                    rw.IoErrKind.Cancelled => { return -2; }
                    default => { return -3; }
                }
            }
        }
    }
}

fn send_error(T: type, stream: mut(T), status: u16, msg: str, metrics: &mt.Metrics) -> void where tr.Transport(T) {
    var r: resp.Response = resp.error_response(status, msg);
    var out: text.String = text.String.new();
    resp.serialize(&r, "GET", false, ^out);
    metrics.errors_total.add(1);
    metrics.bytes_out.add(out.len() as u64);
    match stream.tr_write(out.as_bytes()) {
        Ok(_) => { }
        Err(_) => { }
    }
}

pub fn handle_conn(T: type, stream: mut(T), peer: str, router: &rtm.SharedRouter,
               cfg: &cfgm.Config, metrics: &mt.Metrics, shutdown: &cw.FlagU32) -> void where tr.Transport(T) {
    var pending: text.String = text.String.new();
    while true {
        if shutdown.read() != 0 { break; }
        const pos0: time.Instant = time.Instant.now();
        var req: reqm.Request = reqm.Request.new();
        var got_req: bool = false;
        while !got_req {
            match reqm.parse_head(pending.as_bytes(), cfg.limits) {
                Ok(r) => { req = r; got_req = true; }
                Err(e) => {
                    if e.kind == limits.HttpErrKind.Incomplete {
                        const rc: i32 = read_more(T, stream, ^pending, pos0,
                            cfg.limits.request_timeout_ms, shutdown, metrics);
                        if rc == 1 { continue; }
                        if rc == 0 { return; }
                        if rc == -1 {
                            send_error(T, stream, 408, "request timeout\n", metrics);
                            return;
                        }
                        if rc == -2 { return; }
                        send_error(T, stream, 500, "i/o error\n", metrics);
                        return;
                    }
                    send_error(T, stream, e.status(), e.message(), metrics);
                    return;
                }
            }
        }
        const hlen: usize = req.head_len;
        const pb: []u8 = pending.as_bytes();
        const rest: text.String = text.String.from_bytes(pb[hlen..pb.len]);
        pending = rest;
        req.remote = text.String.from_str(peer);

        // Body framing.
        if req.expect_continue && req.version == reqm.Version.Http11 {
            var want_body: bool = req.chunked;
            match req.content_length {
                Some(n) => { if n > 0 { want_body = true; } }
                None => { }
            }
            if want_body {
                const cont: str = resp.continue_response();
                match stream.tr_write_str(cont) {
                    Ok(_) => { }
                    Err(_) => { return; }
                }
            }
        }
        if req.chunked {
            var body_done: bool = false;
            while !body_done {
                match chunked.decode(pending.as_bytes(), cfg.limits.max_body_bytes) {
                    Ok(d) => {
                        req.body.push_str(d.body.as_str());
                        const pb2: []u8 = pending.as_bytes();
                        pending = text.String.from_bytes(pb2[d.consumed..pb2.len]);
                        body_done = true;
                    }
                    Err(e) => {
                        if e.kind == limits.HttpErrKind.Incomplete {
                            const rc: i32 = read_more(T, stream, ^pending, pos0,
                                cfg.limits.request_timeout_ms, shutdown, metrics);
                            if rc == 1 { continue; }
                            if rc == 0 {
                                send_error(T, stream, 400, "incomplete chunked body\n", metrics);
                                return;
                            }
                            if rc == -1 {
                                send_error(T, stream, 408, "request timeout\n", metrics);
                                return;
                            }
                            if rc == -2 { return; }
                            send_error(T, stream, 500, "i/o error\n", metrics);
                            return;
                        }
                        send_error(T, stream, e.status(), e.message(), metrics);
                        return;
                    }
                }
            }
        } else {
            match req.content_length {
                Some(cl) => {
                    if cl > 0 {
                        while pending.len() < cl {
                            const rc: i32 = read_more(T, stream, ^pending, pos0,
                                cfg.limits.request_timeout_ms, shutdown, metrics);
                            if rc == 1 { continue; }
                            if rc == 0 {
                                send_error(T, stream, 400, "incomplete body\n", metrics);
                                return;
                            }
                            if rc == -1 {
                                send_error(T, stream, 408, "request timeout\n", metrics);
                                return;
                            }
                            if rc == -2 { return; }
                            send_error(T, stream, 500, "i/o error\n", metrics);
                            return;
                        }
                        const pb3: []u8 = pending.as_bytes();
                        req.body = text.String.from_bytes(pb3[0..cl]);
                        pending = text.String.from_bytes(pb3[cl..pb3.len]);
                    }
                }
                None => { }
            }
        }

        const r: resp.Response = dsp.dispatch_with_timeout(&req, router, metrics, cfg.limits.request_timeout_ms);
        metrics.requests_total.add(1);
        const keep: bool = req.keep_alive && !r.close && shutdown.read() == 0
            && (cfg.max_requests == 0 || metrics.requests_total.read() < cfg.max_requests);
        var out: text.String = text.String.new();
        resp.serialize(&r, req.method.as_str(), keep, ^out);
        metrics.bytes_out.add(out.len() as u64);
        if cfg.log_requests {
            var line: text.String = text.String.from_str(req.method.as_str());
            line.push_str(" ");
            line.push_str(req.path.as_str());
            line.push_str(" ");
            u.append_u64(^line, r.status as u64);
            line.push_str(" peer=");
            line.push_str(peer);
            io.eprintln(line.as_str());
        }
        match stream.tr_write(out.as_bytes()) {
            Ok(_) => { }
            Err(_) => { return; }
        }
        if !keep { break; }
    }
}

fn worker_loop(jobs: &cw.StreamQ, router: &rtm.SharedRouter, cfg: &cfgm.Config,
               metrics: &mt.Metrics, shutdown: &cw.FlagU32) -> void {
    while true {
        if shutdown.read() != 0 { break; }
        match jobs.recv() {
            Ok(opt) => {
                match opt {
                    Some(st) => {
                        var s: net.TcpStream = st;
                        const _ = s.set_read_timeout(Option.Some(200 as u64));
                        const _ = s.set_write_timeout(Option.Some(cfg.limits.write_timeout_ms));
                        metrics.connections_active.add(1);
                        var peer: text.String = text.String.from_str("unknown");
                        match s.peer_addr() {
                            Ok(sa) => { peer = peer_string(&sa); }
                            Err(_) => { }
                        }
                        handle_conn(net.TcpStream, ^s, peer.as_str(), router, cfg, metrics, shutdown);
                        metrics.connections_active.sub(1);
                    }
                    None => { break; }
                }
            }
            Err(_) => { break; }
        }
    }
}

pub fn serve(router: &rtm.SharedRouter, cfg: &cfgm.Config) -> i32 {
    const bind_addr: net.SocketAddr = match net.resolve(cfg.bind_host.as_str(), cfg.port) {
        Ok(addrs) => {
            if addrs.len() == 0 {
                io.eprintln("httpd: bind failed: no such host");
                return 1;
            }
            *addrs.get_ref(0)
        }
        Err(e) => {
            var msg: text.String = text.String.from_str("httpd: bind failed: ");
            msg.push_str(e.message());
            io.eprintln(msg.as_str());
            return 1;
        }
    };
    var listener: net.TcpListener = match net.TcpListener.bind(bind_addr) {
        Ok(l) => { l }
        Err(e) => {
            var msg: text.String = text.String.from_str("httpd: bind failed: ");
            msg.push_str(e.message());
            io.eprintln(msg.as_str());
            return 1;
        }
    };
    const local: net.SocketAddr = match listener.local_addr() {
        Ok(a) => { a }
        Err(_) => {
            io.eprintln("httpd: cannot read local address");
            return 1;
        }
    };
    var banner: text.String = text.String.from_str("httpd: listening on ");
    banner.push_str(cfg.bind_host.as_str());
    banner.push_byte(58);
    u.append_u64(^banner, local.port as u64);
    banner.push_str(" workers=");
    u.append_u64(^banner, cfg.limits.workers as u64);
    if cfg.h2 { banner.push_str(" h2"); }
    if cfg.h3 { banner.push_str(" h3"); }
    if cfg.tls_cert.len() > 0 { banner.push_str(" tls"); }
    io.println(banner.as_str());
    const _ = io.flush_stdout();

    const sigset: os.SignalSet = os.SignalSet.empty()
        .with(os.Signal.Interrupt)
        .with(os.Signal.Terminate);
    var signals: os.Signals = match os.Signals.watch(sigset) {
        Ok(s) => { s }
        Err(e) => {
            var msg: text.String = text.String.from_str("httpd: signal setup failed: ");
            msg.push_str(e.message());
            io.eprintln(msg.as_str());
            return 1;
        }
    };

    const metrics: mt.Metrics = mt.Metrics.new();
    const shutdown: cw.FlagU32 = cw.FlagU32.make(0);
    const cap: usize = cfg.limits.max_connections + cfg.limits.workers + 8;
    const jobs: cw.StreamQ = cw.StreamQ.make(cap);
    const workers: usize = cfg.limits.workers;
    const pos0: time.Instant = time.Instant.now();

    scope {
        var wi: usize = 0;
        while wi < workers {
            const _ = spawn worker_loop(&jobs, router, cfg, &metrics, &shutdown);
            wi = wi + 1;
        }

        // Accept loop.
        while shutdown.read() == 0 {
            if !signals.pending().is_empty() {
                shutdown.write(1);
            }
            if cfg.max_requests > 0 && metrics.requests_total.read() >= cfg.max_requests {
                shutdown.write(1);
                break;
            }
            if cfg.shutdown_after_ms > 0 && pos0.elapsed().as_millis() >= cfg.shutdown_after_ms {
                shutdown.write(1);
                break;
            }
            if metrics.shutdown_requests.read() > 0 {
                shutdown.write(1);
                break;
            }
            match listener.accept_timeout(50) {
                Ok(opt) => {
                    match opt {
                        Some(pair) => {
                            const (st0, _peer) = pair;
                            var st: net.TcpStream = st0;
                            if metrics.connections_active.read() >= (cfg.limits.max_connections as u64) {
                                send_error(net.TcpStream, ^st, 503, "too many connections\n", &metrics);
                            } else {
                                metrics.connections_total.add(1);
                                match jobs.send(Some(st)) {
                                    Ok(_) => { }
                                    Err(_) => { }
                                }
                            }
                        }
                        None => { }
                    }
                }
                Err(e) => {
                    match e.kind {
                        rw.IoErrKind.Interrupted => { }
                        rw.IoErrKind.Cancelled => { shutdown.write(1); }
                        default => { const _ = sleep(10); }
                    }
                }
            }
        }
        // Stop accepting, wake workers, and let in-flight requests drain up
        // to the shutdown grace period before the scope barrier joins all.
        shutdown.write(1);
        drop(listener);
        var si: usize = 0;
        while si < workers + 4 {
            match jobs.send(None) {
                Ok(_) => { }
                Err(_) => { break; }
            }
            si = si + 1;
        }
        jobs.close();
        const grace_start: time.Instant = time.Instant.now();
        while metrics.connections_active.read() > 0
            && grace_start.elapsed().as_millis() < cfg.limits.shutdown_grace_ms {
            const _ = sleep(10);
        }
        drop(signals);
    }

    io.println("httpd: shutdown complete");
    const _ = io.flush_stdout();
    var line: text.String = text.String.from_str("httpd: requests=");
    u.append_u64(^line, metrics.requests_total.read());
    line.push_str(" connections=");
    u.append_u64(^line, metrics.connections_total.read());
    line.push_str(" errors=");
    u.append_u64(^line, metrics.errors_total.read());
    line.push_str(" bytes_in=");
    u.append_u64(^line, metrics.bytes_in.read());
    line.push_str(" bytes_out=");
    u.append_u64(^line, metrics.bytes_out.read());
    io.eprintln(line.as_str());
    return 0;
}
