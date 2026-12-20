// static_files.sc: safe static file serving under a configured root.
// 100% safe SafeC. Path policy: percent-decoded request path segments must not
// contain `..`, NUL, or backslash; the canonicalized file path must stay under
// the canonicalized root (so symlinks cannot escape the root).
use text = include(std/str.sc);
use fs = include(std/fs.sc);
use rw = include(std/rw.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use router = include("router.sc");
use u = include("http/util.sc");

pub struct StaticHandler {
    root: text.String,
    max_bytes: u64,
}

pub fn StaticHandler.new(root: str, max_bytes: u64) -> Result(StaticHandler, rw.IoErr) {
    const canon: text.String = fs.canonicalize(root) or else (e) { return Err(e); };
    return Ok(StaticHandler { root: canon, max_bytes: max_bytes });
}

fn hex_digit(c: u8) -> i32 {
    if c >= 48 && c <= 57 { return (c - 48) as i32; }
    if c >= 97 && c <= 102 { return (c - 87) as i32; }
    if c >= 65 && c <= 70 { return (c - 55) as i32; }
    return -1;
}

fn percent_decode(s: str) -> Result(text.String, i32) {
    var out: text.String = text.String.with_capacity(s.len);
    var i: usize = 0;
    while i < s.len {
        const c: u8 = s[i];
        if c == 37 {
            if i + 2 >= s.len { return Err(400); }
            const hi: i32 = hex_digit(s[i + 1]);
            const lo: i32 = hex_digit(s[i + 2]);
            if hi < 0 || lo < 0 { return Err(400); }
            const v: u8 = ((hi * 16 + lo) as u8);
            if v == 0 || v == 92 { return Err(400); }
            out.push_byte(v);
            i = i + 3;
        } else {
            if c == 0 || c == 92 { return Err(400); }
            out.push_byte(c);
            i = i + 1;
        }
    }
    return Ok(out);
}

fn safe_relative(raw: str) -> Result(text.String, i32) {
    const dec: text.String = match percent_decode(raw) {
        Ok(s) => { s }
        Err(c) => { return Err(c); }
    };
    const s: str = dec.as_str();
    var out: text.String = text.String.new();
    var i: usize = 0;
    while i < s.len {
        while i < s.len && s[i] == 47 { i = i + 1; }
        var pos0: usize = i;
        while i < s.len && s[i] != 47 { i = i + 1; }
        if i > pos0 {
            const seg: str = s[pos0..i];
            if seg == ".." { return Err(403); }
            if seg != "." {
                if out.len() > 0 { out.push_byte(47); }
                out.push_str(seg);
            }
        }
    }
    return Ok(out);
}

fn mime_type(path: str) -> str(static) {
    if u.str_ends_with(path, ".html") || u.str_ends_with(path, ".htm") { return "text/html; charset=utf-8"; }
    if u.str_ends_with(path, ".css") { return "text/css; charset=utf-8"; }
    if u.str_ends_with(path, ".js") { return "application/javascript"; }
    if u.str_ends_with(path, ".json") { return "application/json"; }
    if u.str_ends_with(path, ".txt") { return "text/plain; charset=utf-8"; }
    if u.str_ends_with(path, ".svg") { return "image/svg+xml"; }
    if u.str_ends_with(path, ".png") { return "image/png"; }
    if u.str_ends_with(path, ".jpg") || u.str_ends_with(path, ".jpeg") { return "image/jpeg"; }
    if u.str_ends_with(path, ".gif") { return "image/gif"; }
    if u.str_ends_with(path, ".wasm") { return "application/wasm"; }
    return "application/octet-stream";
}

fn read_bounded(path: str, max_bytes: u64) -> Result(text.String, i32) {
    var f: fs.File = match fs.File.open(path) {
        Ok(v) => { v }
        Err(e) => {
            match e.kind {
                rw.IoErrKind.NotFound => { return Err(404); }
                rw.IoErrKind.PermissionDenied => { return Err(403); }
                default => { return Err(500); }
            }
        }
    };
    var out: text.String = text.String.new();
    var buf: [8192]u8;
    while true {
        const n: usize = match f.read(^buf[..]) {
            Ok(v) => { v }
            Err(e) => {
                const _ = e;
                return Err(500);
            }
        };
        if n == 0 { break; }
        if (out.len() as u64) + (n as u64) > max_bytes {
            return Err(413);
        }
        var i: usize = 0;
        while i < n {
            out.push_byte(buf[i]);
            i = i + 1;
        }
    }
    return Ok(out);
}

pub fn static_handler_handle(self: ref(StaticHandler), req: &reqm.Request, params: &router.Params) -> resp.Response {
    var raw: str = "";
    match params.find("*") {
        Some(v) => { raw = v; }
        None => { }
    }
    if raw.len == 0 {
        raw = "index.html";
    }
    const rel: text.String = match safe_relative(raw) {
        Ok(v) => { v }
        Err(code) => {
            if code == 403 { return resp.Response.text(403, "forbidden\n"); }
            return resp.Response.text(400, "bad path\n");
        }
    };
    if rel.len() == 0 {
        return resp.Response.text(404, "not found\n");
    }
    const joined: text.String = text.String.from_str(self.root.as_str());
    var full: text.String = joined;
    full.push_byte(47);
    full.push_str(rel.as_str());
    const canon: text.String = match fs.canonicalize(full.as_str()) {
        Ok(v) => { v }
        Err(e) => {
            match e.kind {
                rw.IoErrKind.NotFound => { return resp.Response.text(404, "not found\n"); }
                rw.IoErrKind.PermissionDenied => { return resp.Response.text(403, "forbidden\n"); }
                default => { return resp.Response.text(500, "i/o error\n"); }
            }
        }
    };
    const cs: str = canon.as_str();
    const rs: str = self.root.as_str();
    if cs.len <= rs.len || cs[0..rs.len] != rs || cs[rs.len] != 47 {
        return resp.Response.text(403, "forbidden\n");
    }
    const meta = match fs.stat(cs) {
        Ok(m) => { m }
        Err(_) => { return resp.Response.text(404, "not found\n"); }
    };
    if meta.kind != fs.FileKind.File {
        return resp.Response.text(404, "not found\n");
    }
    var etag: text.String = text.String.from_str("\"");
    u.append_hex_u64(^etag, meta.len);
    etag.push_byte(45);
    u.append_hex_u64(^etag, meta.modified_ns as u64);
    etag.push_byte(34);
    match req.header_value("if-none-match") {
        Some(v) => {
            if u.str_equal(v, etag.as_str()) {
                var nr: resp.Response = resp.Response.empty(304);
                nr.set_header("ETag", etag.as_str());
                return nr;
            }
        }
        None => { }
    }
    if meta.len > self.max_bytes {
        return resp.Response.text(413, "file too large\n");
    }
    const body: text.String = match read_bounded(cs, self.max_bytes) {
        Ok(b) => { b }
        Err(code) => {
            if code == 404 { return resp.Response.text(404, "not found\n"); }
            if code == 403 { return resp.Response.text(403, "forbidden\n"); }
            if code == 413 { return resp.Response.text(413, "file too large\n"); }
            return resp.Response.text(500, "i/o error\n");
        }
    };
    var r: resp.Response = resp.Response.new(200);
    r.body = body;
    r.set_header("Content-Type", mime_type(cs));
    r.set_header("ETag", etag.as_str());
    r.set_header("X-Content-Type-Options", "nosniff");
    return r;
}

satisfy router.Handler(StaticHandler) {
    const handle = static_handler_handle;
}

pub fn register(r: ^router.Router, root: str, max_bytes: u64) -> Result(void, router.RouteErr) {
    var h: StaticHandler = match StaticHandler.new(root, max_bytes) {
        Ok(v) => { v }
        Err(_) => { return Err(router.RouteErr { kind: router.RouteErrKind.InvalidPattern }); }
    };
    return r.register_handler("GET", "/static/*", box(h));
}
