// http/request.sc: shared transport-neutral Request model and the bounded
// HTTP/1.1 request-head parser.
// 100% safe SafeC: no unsafe, no raw pointers, no foreign calls.
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use limits = include("http/limits.sc");
use u = include("http/util.sc");

pub enum Version {
    Http10,
    Http11,
}

pub struct Header {
    pub name: text.String,
    pub value: text.String,
}

pub struct Request {
    pub method: text.String,
    pub target: text.String,
    pub path: text.String,
    pub query: text.String,
    pub version: Version,
    pub headers: vec.Vec(Header),
    pub body: text.String,
    pub keep_alive: bool,
    pub remote: text.String,
    // HTTP/1.1 framing metadata (unused by HTTP/2/3 adapters).
    pub content_length: Option(usize),
    pub chunked: bool,
    pub expect_continue: bool,
    pub head_len: usize,
}

pub fn Request.new() -> Request {
    return Request {
        method: text.String.new(),
        target: text.String.new(),
        path: text.String.new(),
        query: text.String.new(),
        version: Version.Http11,
        headers: vec.Vec.new(),
        body: text.String.new(),
        keep_alive: true,
        remote: text.String.new(),
        content_length: None,
        chunked: false,
        expect_continue: false,
        head_len: 0,
    };
}

pub fn Request.header_value(a: lifetime, self: ref(a, Request), name: str) -> Option(str(a)) {
    var i: usize = 0;
    while i < self.headers.len() {
        const h: &Header = self.headers.get_ref(i);
        if u.str_eq_nocase(h.name.as_str(), name) {
            return Some(h.value.as_str());
        }
        i = i + 1;
    }
    return None;
}

fn has_content_length(self: ^Request) -> bool {
    match self.content_length {
        Some(_) => { return true; }
        None => { return false; }
    }
}

pub fn Request.has_header(self: ref(Request), name: str) -> bool {
    match self.header_value(name) {
        Some(_) => { return true; }
        None => { return false; }
    }
}

pub fn Request.header_has_token(self: ref(Request), name: str, token: str) -> bool {
    var i: usize = 0;
    while i < self.headers.len() {
        const h: &Header = self.headers.get_ref(i);
        if u.str_eq_nocase(h.name.as_str(), name) {
            const v: str = h.value.as_str();
            var pos0: usize = 0;
            var k: usize = 0;
            while k <= v.len {
                if k == v.len || v[k] == 44 {
                    var a: usize = pos0;
                    var b: usize = k;
                    while a < b && (v[a] == 32 || v[a] == 9) { a = a + 1; }
                    while b > a && (v[b - 1] == 32 || v[b - 1] == 9) { b = b - 1; }
                    if u.str_eq_nocase(v[a..b], token) { return true; }
                    pos0 = k + 1;
                }
                k = k + 1;
            }
        }
        i = i + 1;
    }
    return false;
}

fn is_token_char(c: u8) -> bool {
    if c >= 48 && c <= 57 { return true; }
    if c >= 65 && c <= 90 { return true; }
    if c >= 97 && c <= 122 { return true; }
    if c == 33 || c == 35 || c == 36 || c == 37 || c == 38 || c == 39
       || c == 42 || c == 43 || c == 45 || c == 46 || c == 94 || c == 95
       || c == 96 || c == 124 || c == 126 {
        return true;
    }
    return false;
}

fn valid_token(s: str) -> bool {
    if s.len == 0 { return false; }
    var i: usize = 0;
    while i < s.len {
        if !is_token_char(s[i]) { return false; }
        i = i + 1;
    }
    return true;
}

fn valid_header_value(s: str) -> bool {
    var i: usize = 0;
    while i < s.len {
        const c: u8 = s[i];
        if c < 32 && c != 9 { return false; }
        if c == 127 { return false; }
        i = i + 1;
    }
    return true;
}

fn find_head_end(buf: []u8) -> Option(usize) {
    if buf.len < 4 { return None; }
    var i: usize = 0;
    while i + 3 < buf.len {
        if buf[i] == 13 && buf[i + 1] == 10 && buf[i + 2] == 13 && buf[i + 3] == 10 {
            return Some(i);
        }
        i = i + 1;
    }
    return None;
}

fn has_bare_lf(buf: []u8, end: usize) -> bool {
    var i: usize = 0;
    while i < end {
        if buf[i] == 10 && (i == 0 || buf[i - 1] != 13) { return true; }
        if buf[i] == 13 && (i + 1 >= end || buf[i + 1] != 10) { return true; }
        i = i + 1;
    }
    return false;
}

fn parse_request_line(line: []u8, req: ^Request, lim: limits.Limits) -> Result(void, limits.HttpErr) {
    if line.len == 0 || line.len > lim.max_request_line {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.LineTooLong, os: 0 });
    }
    var sp1: usize = line.len;
    var i: usize = 0;
    while i < line.len {
        if line[i] == 32 { sp1 = i; break; }
        i = i + 1;
    }
    if sp1 == 0 || sp1 >= line.len {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    var sp2: usize = line.len;
    i = sp1 + 1;
    while i < line.len {
        if line[i] == 32 { sp2 = i; break; }
        i = i + 1;
    }
    if sp2 <= sp1 + 1 || sp2 >= line.len {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    i = sp2 + 1;
    while i < line.len {
        if line[i] == 32 { return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 }); }
        i = i + 1;
    }
    const method_s: text.String = text.String.from_bytes(line[0..sp1]);
    const target_s: text.String = text.String.from_bytes(line[sp1 + 1..sp2]);
    const version_s: text.String = text.String.from_bytes(line[sp2 + 1..line.len]);
    if !valid_token(method_s.as_str()) {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    if version_s.as_str() == "HTTP/1.1" {
        req.version = Version.Http11;
    } else if version_s.as_str() == "HTTP/1.0" {
        req.version = Version.Http10;
    } else if version_s.as_str() == "HTTP/2" || version_s.as_str() == "HTTP/3" {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.UnsupportedVersion, os: 0 });
    } else {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    if target_s.len() == 0 {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    const ts: str = target_s.as_str();
    var t: usize = 0;
    while t < ts.len {
        if ts[t] <= 32 || ts[t] == 127 {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
        }
        t = t + 1;
    }
    if ts[0] != 47 && ts != "*" {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    var qpos: usize = ts.len;
    t = 0;
    while t < ts.len {
        if ts[t] == 63 { qpos = t; break; }
        t = t + 1;
    }
    req.path = text.String.from_bytes(line[sp1 + 1..sp1 + 1 + qpos]);
    if qpos < ts.len {
        req.query = text.String.from_bytes(line[sp1 + 1 + qpos + 1..sp2]);
    }
    req.method = method_s;
    req.target = target_s;
    return Ok();
}

fn parse_header_line(line: []u8, req: ^Request, lim: limits.Limits) -> Result(void, limits.HttpErr) {
    if line.len == 0 {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    if line[0] == 32 || line[0] == 9 {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    var colon: usize = line.len;
    var i: usize = 0;
    while i < line.len {
        if line[i] == 58 { colon = i; break; }
        i = i + 1;
    }
    if colon == 0 || colon >= line.len {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    const name_s: text.String = text.String.from_bytes(line[0..colon]);
    if !valid_token(name_s.as_str()) {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    var a: usize = colon + 1;
    var b: usize = line.len;
    while a < b && (line[a] == 32 || line[a] == 9) { a = a + 1; }
    while b > a && (line[b - 1] == 32 || line[b - 1] == 9) { b = b - 1; }
    const value_s: text.String = text.String.from_bytes(line[a..b]);
    if !valid_header_value(value_s.as_str()) {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    if req.headers.len() >= lim.max_headers {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.TooManyHeaders, os: 0 });
    }
    const nm: str = name_s.as_str();
    const val: str = value_s.as_str();
    if u.str_eq_nocase(nm, "content-length") {
        if has_content_length(req) || req.chunked {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.ConflictingFraming, os: 0 });
        }
        const cl_opt: Option(u64) = u.parse_u64(val);
        const cl: u64 = match cl_opt {
            Some(v) => { v }
            None => { return Err(limits.HttpErr { kind: limits.HttpErrKind.BadContentLength, os: 0 }); }
        };
        if cl > (lim.max_body_bytes as u64) {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.BodyTooLarge, os: 0 });
        }
        req.content_length = Some(cl as usize);
    } else if u.str_eq_nocase(nm, "transfer-encoding") {
        if req.chunked || has_content_length(req) {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.ConflictingFraming, os: 0 });
        }
        if !u.str_eq_nocase(val, "chunked") {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.UnsupportedTransferEncoding, os: 0 });
        }
        req.chunked = true;
    } else if u.str_eq_nocase(nm, "connection") {
        if u.str_eq_nocase(val, "close") {
            req.keep_alive = false;
        } else if u.str_eq_nocase(val, "keep-alive") {
            if req.version == Version.Http10 { req.keep_alive = true; }
        }
    } else if u.str_eq_nocase(nm, "expect") {
        if u.str_eq_nocase(val, "100-continue") { req.expect_continue = true; }
    }
    req.headers.push(Header { name: name_s, value: value_s });
    return Ok();
}

// Parse the request head from a buffer that starts at a request boundary.
// Returns Incomplete if the header terminator has not arrived yet.
pub fn parse_head(buf: []u8, lim: limits.Limits) -> Result(Request, limits.HttpErr) {
    const end_opt: Option(usize) = find_head_end(buf);
    const end: usize = match end_opt {
        Some(e) => { e }
        None => {
            if buf.len > lim.max_header_bytes {
                return Err(limits.HttpErr { kind: limits.HttpErrKind.HeaderTooLarge, os: 0 });
            }
            return Err(limits.HttpErr { kind: limits.HttpErrKind.Incomplete, os: 0 });
        }
    };
    if end + 4 > lim.max_header_bytes {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.HeaderTooLarge, os: 0 });
    }
    if has_bare_lf(buf, end) {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    var req: Request = Request.new();
    req.version = Version.Http11;
    req.keep_alive = true;
    var pos: usize = 0;
    var first: bool = true;
    while pos < end {
        var nl: usize = pos;
        while nl + 1 < end && !(buf[nl] == 13 && buf[nl + 1] == 10) {
            nl = nl + 1;
        }
        if nl + 1 >= end { nl = end; }
        const line: []u8 = buf[pos..nl];
        if first {
            match parse_request_line(line, ^req, lim) {
                Err(e) => { return Err(e); }
                Ok(_) => { }
            }
            first = false;
        } else {
            match parse_header_line(line, ^req, lim) {
                Err(e) => { return Err(e); }
                Ok(_) => { }
            }
        }
        if nl == end { break; }
        pos = nl + 2;
    }
    if first {
        return Err(limits.HttpErr { kind: limits.HttpErrKind.BadRequest, os: 0 });
    }
    if req.version == Version.Http10 {
        req.keep_alive = req.header_has_token("connection", "keep-alive");
    }
    if req.header_has_token("connection", "close") {
        req.keep_alive = false;
    }
    req.head_len = end + 4;
    return Ok(req);
}

// Build a Request for a non-HTTP/1.1 transport (HTTP/2 or HTTP/3 stream) from
// already-decoded method/target/headers/body.
pub fn request_from_parts(method: str, target: str, headers: vec.Vec(Header), body: text.String, remote: str) -> Request {
    var req: Request = Request.new();
    req.method = text.String.from_str(method);
    req.target = text.String.from_str(target);
    req.version = Version.Http11;
    var qpos: usize = target.len;
    var t: usize = 0;
    while t < target.len {
        if target[t] == 63 { qpos = t; break; }
        t = t + 1;
    }
    req.path = text.String.from_str(target[0..qpos]);
    if qpos < target.len {
        req.query = text.String.from_str(target[qpos + 1..target.len]);
    }
    req.headers = headers;
    req.body = body;
    req.remote = text.String.from_str(remote);
    req.keep_alive = true;
    return req;
}
