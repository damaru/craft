// Minimal HTTP/1.1 client for the json_rpc example (example-local, not part of
// libsafec).  It speaks `POST http://host[:port]/path` over std/net's
// TcpStream and returns the raw response body as a String.
use net = include(std/net.sc);
use text = include(std/str.sc);
use rw = include(std/rw.sc);

pub enum HttpErrKind {
    BadUrl,
    Connect,
    Io,
    TooLarge,
}

pub struct HttpErr {
    pub kind: HttpErrKind,
    pub os: i32,
}

pub fn HttpErr.message(self: &HttpErr) -> str(static) {
    const k: HttpErrKind = self.kind;
    match k {
        HttpErrKind.BadUrl   => { return "invalid URL"; }
        HttpErrKind.Connect  => { return "connection failed"; }
        HttpErrKind.Io       => { return "i/o error"; }
        HttpErrKind.TooLarge => { return "response too large"; }
    }
}

fn starts_with(s: str, p: str) -> bool {
    if s.len < p.len { return false; }
    var i: usize = 0;
    while i < p.len {
        if s[i] != p[i] { return false; }
        i = i + 1;
    }
    return true;
}

fn push_u64(out: ^text.String, v: u64) -> void {
    var digits: [20]u8;
    var n: usize = 0;
    var x: u64 = v;
    if x == 0 {
        out.push_byte(48);
        return;
    }
    while x > 0 {
        digits[n] = ((x % 10) + 48) as u8;
        n = n + 1;
        x = x / 10;
    }
    while n > 0 {
        n = n - 1;
        out.push_byte(digits[n]);
    }
}

pub fn post(url: str, body: []u8) -> Result(text.String, HttpErr) {
    if !starts_with(url, "http://") {
        return Err(HttpErr { kind: HttpErrKind.BadUrl, os: 0 });
    }
    var host_start: usize = 7;
    var host_end: usize = url.len;
    var path_start: usize = url.len;
    var i: usize = host_start;
    while i < url.len {
        if url[i] == 47 {
            host_end = i;
            path_start = i;
            break;
        }
        i = i + 1;
    }
    var port: u16 = 80;
    var colon: usize = host_end;
    i = host_start;
    while i < host_end {
        if url[i] == 58 {
            colon = i;
            break;
        }
        i = i + 1;
    }
    if colon < host_end {
        var pv: u32 = 0;
        i = colon + 1;
        while i < host_end {
            if url[i] < 48 || url[i] > 57 {
                return Err(HttpErr { kind: HttpErrKind.BadUrl, os: 0 });
            }
            pv = pv * 10 + ((url[i] as u32) - 48);
            if pv > 65535 {
                return Err(HttpErr { kind: HttpErrKind.BadUrl, os: 0 });
            }
            i = i + 1;
        }
        if i == colon + 1 {
            return Err(HttpErr { kind: HttpErrKind.BadUrl, os: 0 });
        }
        port = pv as u16;
        host_end = colon;
    }
    if host_end <= host_start {
        return Err(HttpErr { kind: HttpErrKind.BadUrl, os: 0 });
    }
    const host: str = url[host_start..host_end];
    const path: str = if path_start < url.len { url[path_start..url.len] } else { "/" };

    var stream: net.TcpStream = net.TcpStream.connect_host(host, port) or else (e) {
        return Err(HttpErr { kind: HttpErrKind.Connect, os: e.os });
    };

    var req: text.String = text.String.new();
    req.push_str("POST ");
    req.push_str(path);
    req.push_str(" HTTP/1.1\r\nHost: ");
    req.push_str(host);
    req.push_str("\r\nConnection: close\r\nContent-Type: application/json\r\nContent-Length: ");
    push_u64(^req, body.len as u64);
    req.push_str("\r\n\r\n");
    // body bytes
    var bi: usize = 0;
    while bi < body.len {
        req.push_byte(body[bi]);
        bi = bi + 1;
    }
    // Send the whole request, looping over partial writes and retrying EINTR.
    match rw.write_all(^stream, req.as_bytes()) {
        Result.Ok(_) => { }
        Result.Err(e) => { return Err(HttpErr { kind: HttpErrKind.Io, os: e.os }); }
    }

    // Read the whole response, capped so a misbehaving server cannot make us
    // allocate without bound.
    const MAX_RESP: usize = 64 * 1024 * 1024; // 64 MiB
    var out: text.String = text.String.new();
    var buf: [4096]u8;
    while true {
        const n: usize = stream.read(^buf[..]) or else (e) {
            return Err(HttpErr { kind: HttpErrKind.Io, os: e.os });
        };
        if n == 0 { break; }
        var k: usize = 0;
        while k < n {
            out.push_byte(buf[k]);
            k = k + 1;
        }
        if out.len() > MAX_RESP {
            return Err(HttpErr { kind: HttpErrKind.TooLarge, os: 0 });
        }
    }

    // Strip the header block: everything up to and including the first blank
    // line (\r\n\r\n) is headers; the remainder is the response body.
    const resp = out.as_bytes();
    var sep: i64 = -1;
    var hi: usize = 0;
    while hi + 3 < resp.len {
        if resp[hi] == 13 && resp[hi + 1] == 10 && resp[hi + 2] == 13 && resp[hi + 3] == 10 {
            sep = hi as i64;
            break;
        }
        hi = hi + 1;
    }
    if sep < 0 {
        // No terminating blank line; return what we got as the body.
        return Ok(out);
    }
    const body_start: usize = (sep + 4) as usize;
    return Ok(text.String.from_bytes(resp[body_start..resp.len]));
}
