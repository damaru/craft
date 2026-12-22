// server_tls.sc: TLS (OpenSSL) accept/worker server reusing the HTTP/1.1 core
// through the safe Transport interface; ALPN h2 hooks into the HTTP/2 adapter.
// 100% safe SafeC (OpenSSL FFI is isolated in ffi/tls_openssl.sc).
use net = include(std/net.sc);
use rw = include(std/rw.sc);
use io = include(std/io.sc);
use os = include(std/os.sc);
use text = include(std/str.sc);
use time = include(std/time.sc);
use rtm = include("router.sc");
use cfgm = include("config.sc");
use cw = include("sync_support.sc");
use mt = include("metrics.sc");
use u = include("http/util.sc");
use srv = include("server.sc");
use tls = include("ffi/tls_openssl.sc");
use h2 = include("ffi/h2_nghttp2.sc");


fn tls_write_all(ts: ^tls.TlsStream, data: []u8) -> bool {
    var off: usize = 0;
    while off < data.len {
        match ts.write(data[off..data.len]) {
            Ok(n) => {
                if n == 0 { return false; }
                off = off + n;
            }
            Err(_) => { return false; }
        }
    }
    return true;
}

fn h2_conn_loop(ts: ^tls.TlsStream, router: &rtm.SharedRouter, cfg: &cfgm.Config,
                metrics: &mt.Metrics, shutdown: &cw.FlagU32) -> void {
    var conn: h2.H2Conn = match h2.H2Conn.new(cfg.limits.max_streams, cfg.limits.max_headers,
                                             cfg.limits.max_header_bytes, cfg.limits.max_body_bytes) {
        Ok(c) => { c }
        Err(e) => {
            metrics.errors_total.add(1);
            if cfg.log_requests {
                var msg: text.String = text.String.from_str("h2 init error: ");
                msg.push_str(e.message());
                io.eprintln(msg.as_str());
            }
            return;
        }
    };
    // Send initial SETTINGS.
    var out: text.String = text.String.new();
    match conn.drain(^out) {
        Ok(_) => { }
        Err(_) => { return; }
    }
    if out.len() > 0 {
        if !tls_write_all(ts, out.as_bytes()) { return; }
        metrics.bytes_out.add(out.len() as u64);
    }
    var buf: [16384]u8;
    while true {
        if shutdown.read() != 0 {
            conn.close_goaway();
            var go: text.String = text.String.new();
            match conn.drain(^go) {
                Ok(_) => { }
                Err(_) => { }
            }
            if go.len() > 0 {
                const _ = tls_write_all(ts, go.as_bytes());
            }
            break;
        }
        if !conn.want_read() && !conn.want_write() { break; }
        var n: usize = 0;
        match ts.read(^buf[..]) {
            Ok(v) => { n = v; }
            Err(e) => {
                match e.kind {
                    rw.IoErrKind.TimedOut => { continue; }
                    rw.IoErrKind.Interrupted => { continue; }
                    default => { break; }
                }
            }
        }
        if n == 0 { break; }
        metrics.bytes_in.add(n as u64);
        match conn.feed(buf[0..n]) {
            Ok(_) => { }
            Err(e) => {
                metrics.errors_total.add(1);
                if cfg.log_requests {
                    var msg: text.String = text.String.from_str("h2 feed error: ");
                    msg.push_str(e.message());
                    io.eprintln(msg.as_str());
                }
                break;
            }
        }
        conn.dispatch_ready(router);
        var out2: text.String = text.String.new();
        match conn.drain(^out2) {
            Ok(_) => { }
            Err(_) => { break; }
        }
        if out2.len() > 0 {
            metrics.bytes_out.add(out2.len() as u64);
            if !tls_write_all(ts, out2.as_bytes()) { break; }
        }
    }
    metrics.requests_total.add(1);
}

fn tls_worker(jobs: &cw.StreamQ, tcfg: &tls.TlsConfig, router: &rtm.SharedRouter,
              cfg: &cfgm.Config, metrics: &mt.Metrics, shutdown: &cw.FlagU32) -> void {
    while true {
        if shutdown.read() != 0 { break; }
        match jobs.recv() {
            Ok(opt) => {
                match opt {
                    Some(st) => {
                        var raw: net.TcpStream = st;
                        metrics.connections_active.add(1);
                        var peer: text.String = text.String.from_str("unknown");
                        match raw.peer_addr() {
                            Ok(sa) => { peer = srv.peer_string(&sa); }
                            Err(_) => { }
                        }
                        const hs_ms: u64 = if cfg.limits.request_timeout_ms > 0 { cfg.limits.request_timeout_ms } else { 5000 };
                        var ts: tls.TlsStream = match tls.TlsStream.handshake(tcfg, raw, hs_ms) {
                            Ok(v) => { v }
                            Err(e) => {
                                metrics.errors_total.add(1);
                                metrics.connections_active.sub(1);
                                if cfg.log_requests {
                                    var msg: text.String = text.String.from_str("tls handshake error: ");
                                    msg.push_str(e.message());
                                    io.eprintln(msg.as_str());
                                }
                                continue;
                            }
                        };
                        ts.set_timeouts(200, cfg.limits.write_timeout_ms);
                        if cfg.h2 && ts.alpn() == "h2" {
                            h2_conn_loop(^ts, router, cfg, metrics, shutdown);
                        } else {
                            srv.handle_conn(tls.TlsStream, ^ts, peer.as_str(), router, cfg, metrics, shutdown);
                        }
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
    if cfg.tls_cert.len() == 0 || cfg.tls_key.len() == 0 {
        io.eprintln("httpd: --tls-cert and --tls-key are required for the TLS variant");
        return 2;
    }
    const prefer_h2: bool = cfg.h2 && u.str_contains(cfg.alpn.as_str(), "h2");
    var tcfg: tls.TlsConfig = match tls.TlsConfig.new(cfg.tls_cert.as_str(), cfg.tls_key.as_str(), prefer_h2) {
        Ok(c) => { c }
        Err(e) => {
            var msg: text.String = text.String.from_str("httpd: TLS config failed: ");
            msg.push_str(e.message());
            io.eprintln(msg.as_str());
            return 1;
        }
    };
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
        Err(_) => { io.eprintln("httpd: cannot read local address"); return 1; }
    };
    var banner: text.String = text.String.from_str("httpd: listening on ");
    banner.push_str(cfg.bind_host.as_str());
    banner.push_byte(58);
    u.append_u64(^banner, local.port as u64);
    banner.push_str(" tls workers=");
    u.append_u64(^banner, cfg.limits.workers as u64);
    if prefer_h2 { banner.push_str(" h2"); }
    io.println(banner.as_str());
    const _ = io.flush_stdout();

    const sigset: os.SignalSet = os.SignalSet.empty()
        .with(os.Signal.Interrupt)
        .with(os.Signal.Terminate);
    var signals: os.Signals = match os.Signals.watch(sigset) {
        Ok(s) => { s }
        Err(_) => { io.eprintln("httpd: signal setup failed"); return 1; }
    };

    const metrics: mt.Metrics = mt.Metrics.new();
    const shutdown: cw.FlagU32 = cw.FlagU32.make(0);
    const cap: usize = cfg.limits.max_connections + cfg.limits.workers + 8;
    const jobs: cw.StreamQ = cw.StreamQ.make(cap);
    const workers: usize = cfg.limits.workers;
    const t0: time.Instant = time.Instant.now();

    scope {
        var wi: usize = 0;
        while wi < workers {
            const _ = spawn tls_worker(&jobs, &tcfg, router, cfg, &metrics, &shutdown);
            wi = wi + 1;
        }
        while shutdown.read() == 0 {
            if !signals.pending().is_empty() { shutdown.write(1); }
            if cfg.max_requests > 0 && metrics.requests_total.read() >= cfg.max_requests {
                shutdown.write(1);
                break;
            }
            if cfg.shutdown_after_ms > 0 && t0.elapsed().as_millis() >= cfg.shutdown_after_ms {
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
                                var out: text.String = text.String.from_str("HTTP/1.1 503 Service Unavailable\r\nContent-Length: 22\r\nConnection: close\r\n\r\ntoo many connections\n");
                                match rw.write_all(^st, out.as_bytes()) {
                                    Ok(_) => { }
                                    Err(_) => { }
                                }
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
        const grace_t0: time.Instant = time.Instant.now();
        while metrics.connections_active.read() > 0
            && grace_t0.elapsed().as_millis() < cfg.limits.shutdown_grace_ms {
            const _ = sleep(10);
        }
        drop(signals);
    }
    io.println("httpd: shutdown complete");
    const _ = io.flush_stdout();
    return 0;
}
