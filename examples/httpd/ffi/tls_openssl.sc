// ffi/tls_openssl.sc: safe OpenSSL TLS 1.2/1.3 wrapper (ALPN, handshake,
// read/write, clean close).
//
// SAFETY BOUNDARY: this is an FFI adapter. Every `unsafe` block, `cinclude`,
// and raw pointer conversion for OpenSSL lives here; the exported API is safe
// SafeC. Ownership: TlsConfig owns one SSL_CTX and frees it in Drop;
// TlsStream owns one SSL object and the TcpStream fd, shuts down and frees
// both in Drop. TlsConfig is safe to share between worker tasks: OpenSSL
// SSL_CTX is immutable after configuration and thread-safe for SSL_new.
use text = include(std/str.sc);
use net = include(std/net.sc);
use rw = include(std/rw.sc);
use error = include(std/error.sc);
use tr = include("transport.sc");
use ssl = cinclude("openssl/ssl.h");

extern "C" {
    // The C function-pointer typedef is untranslatable by cinclude (Q67), so
    // the ALPN setter is declared by hand with the header's C signature.
    fn SSL_CTX_set_alpn_select_cb(
        c: ptr ssl.SSL_CTX,
        cb: (ptr ssl.SSL, ptr ptr const c_uchar, ptr c_uchar, ptr const c_uchar, c_uint, ptr void) -> c_int,
        arg: ptr void) -> void;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
}

const ALPN_H2_BYTES: [2]u8 = [104, 50];
const ALPN_H1_BYTES: [8]u8 = [104, 116, 116, 112, 47, 49, 46, 49];
const MAX_IO_CHUNK: usize = 1024 * 1024;

pub enum TlsErrKind {
    Config,
    Cert,
    Key,
    Handshake,
    Alpn,
    Io,
}

pub struct TlsErr {
    pub kind: TlsErrKind,
    pub code: i32,
}

pub fn TlsErr.message(self: &TlsErr) -> str(static) {
    match self.kind {
        TlsErrKind.Config    => { return "TLS config failed"; }
        TlsErrKind.Cert      => { return "TLS certificate load failed"; }
        TlsErrKind.Key       => { return "TLS private key load failed"; }
        TlsErrKind.Handshake => { return "TLS handshake failed"; }
        TlsErrKind.Alpn      => { return "TLS ALPN selection failed"; }
        TlsErrKind.Io        => { return "TLS i/o failed"; }
    }
}

fn alpn_has(inp: ptr const c_uchar, inlen: c_uint, want: str) -> bool {
    unsafe {
        const n: usize = inlen as usize;
        var pos: usize = 0;
        while pos < n {
            const l: usize = (inp[pos] as u8) as usize;
            if pos + 1 + l > n { return false; }
            if l == want.len {
                var ok: bool = true;
                var i: usize = 0;
                while i < l {
                    if (inp[pos + 1 + i] as u8) != want[i] { ok = false; break; }
                    i = i + 1;
                }
                if ok { return true; }
            }
            pos = pos + 1 + l;
        }
        return false;
    }
}

pub extern "C" fn httpd_tls_alpn_h2(s: ptr ssl.SSL, out: ptr ptr const c_uchar, outlen: ptr c_uchar,
                                    inp: ptr const c_uchar, inlen: c_uint, arg: ptr void) -> c_int {
    const _ = s;
    const _ = arg;
    if alpn_has(inp, inlen, "h2") {
        unsafe {
            *out = raw_ptr(ALPN_H2_BYTES) as ptr const c_uchar;
            *outlen = 2;
        }
        return 0;
    }
    if alpn_has(inp, inlen, "http/1.1") {
        unsafe {
            *out = raw_ptr(ALPN_H1_BYTES) as ptr const c_uchar;
            *outlen = 8;
        }
        return 0;
    }
    return 3; // SSL_TLSEXT_ERR_NOACK
}

pub extern "C" fn httpd_tls_alpn_h1(s: ptr ssl.SSL, out: ptr ptr const c_uchar, outlen: ptr c_uchar,
                                    inp: ptr const c_uchar, inlen: c_uint, arg: ptr void) -> c_int {
    const _ = s;
    const _ = arg;
    if alpn_has(inp, inlen, "http/1.1") {
        unsafe {
            *out = raw_ptr(ALPN_H1_BYTES) as ptr const c_uchar;
            *outlen = 8;
        }
        return 0;
    }
    return 3;
}

pub struct TlsConfig {
    ctx: ptr void,
    prefer_h2: bool,
}

pub fn TlsConfig.new(cert_path: str, key_path: str, prefer_h2: bool) -> Result(TlsConfig, TlsErr) {
    const cert_c: text.CString = match text.CString.from_str(cert_path) {
        Ok(c) => { c }
        Err(_) => { return Err(TlsErr { kind: TlsErrKind.Config, code: 0 }); }
    };
    const key_c: text.CString = match text.CString.from_str(key_path) {
        Ok(c) => { c }
        Err(_) => { return Err(TlsErr { kind: TlsErrKind.Config, code: 0 }); }
    };
    var ctx: ptr ssl.SSL_CTX = null;
    unsafe {
        ctx = ssl.SSL_CTX_new(ssl.TLS_server_method());
    }
    if ctx == null {
        return Err(TlsErr { kind: TlsErrKind.Config, code: 0 });
    }
    var rc: c_int = 0;
    unsafe {
        rc = ssl.SSL_CTX_use_certificate_chain_file(ctx, cert_c.as_ptr());
    }
    if rc != 1 {
        unsafe { ssl.SSL_CTX_free(ctx); }
        return Err(TlsErr { kind: TlsErrKind.Cert, code: rc as i32 });
    }
    unsafe {
        rc = ssl.SSL_CTX_use_PrivateKey_file(ctx, key_c.as_ptr(), 1); // SSL_FILETYPE_PEM
    }
    if rc != 1 {
        unsafe { ssl.SSL_CTX_free(ctx); }
        return Err(TlsErr { kind: TlsErrKind.Key, code: rc as i32 });
    }
    unsafe {
        rc = ssl.SSL_CTX_check_private_key(ctx);
    }
    if rc != 1 {
        unsafe { ssl.SSL_CTX_free(ctx); }
        return Err(TlsErr { kind: TlsErrKind.Key, code: rc as i32 });
    }
    unsafe {
        if prefer_h2 {
            SSL_CTX_set_alpn_select_cb(ctx, httpd_tls_alpn_h2, null);
        } else {
            SSL_CTX_set_alpn_select_cb(ctx, httpd_tls_alpn_h1, null);
        }
    }
    const ctx_v: ptr void = unsafe { ctx as ptr void };
    return Ok(TlsConfig { ctx: ctx_v, prefer_h2: prefer_h2 });
}

pub fn tls_config_drop(self: ^TlsConfig) -> void {
    if self.ctx != null {
        unsafe { ssl.SSL_CTX_free(self.ctx as ptr ssl.SSL_CTX); }
        self.ctx = null;
    }
}

satisfy Drop(TlsConfig) { const drop = tls_config_drop; }

// SSL_CTX is immutable after configuration; sharing it across worker tasks is
// safe (documented OpenSSL contract for SSL_CTX_new + SSL_new).
unsafe satisfy Send(TlsConfig) { }
unsafe satisfy Sync(TlsConfig) { }

pub struct TlsStream {
    ssl_obj: ptr void,
    stream: Option(net.TcpStream),
    alpn_name: text.String,
}

fn io_err(kind: rw.IoErrKind, code: i32) -> rw.IoErr {
    return rw.IoErr { kind: kind, os: code };
}

fn map_ssl_error(ssl_obj: ptr void, ret: c_int) -> rw.IoErr {
    var err: c_int = 0;
    unsafe { err = ssl.SSL_get_error(ssl_obj as ptr const ssl.SSL, ret); }
    if err == 6 { return io_err(rw.IoErrKind.UnexpectedEof, err as i32); } // ZERO_RETURN
    if err == 2 || err == 3 { return io_err(rw.IoErrKind.TimedOut, err as i32); } // WANT_READ/WRITE
    if err == 5 { // SYSCALL
        const en: c_int = error.errno();
        if en == 11 || en == 115 { return io_err(rw.IoErrKind.TimedOut, en as i32); }
        if en == 4 { return io_err(rw.IoErrKind.Interrupted, en as i32); }
        if en == 32 { return io_err(rw.IoErrKind.BrokenPipe, en as i32); }
        return io_err(rw.IoErrKind.Other, en as i32);
    }
    return io_err(rw.IoErrKind.Other, err as i32);
}

pub fn TlsStream.handshake(cfg: &TlsConfig, stream: net.TcpStream, timeout_ms: u64) -> Result(TlsStream, TlsErr) {
    var s: net.TcpStream = stream;
    if timeout_ms > 0 {
        const _ = s.set_read_timeout(Option.Some(timeout_ms));
        const _ = s.set_write_timeout(Option.Some(timeout_ms));
    }
    var ssl_obj: ptr ssl.SSL = null;
    unsafe {
        ssl_obj = ssl.SSL_new(cfg.ctx as ptr ssl.SSL_CTX);
    }
    if ssl_obj == null {
        return Err(TlsErr { kind: TlsErrKind.Config, code: 0 });
    }
    const fd: c_int = s.handle() as c_int;
    unsafe {
        if ssl.SSL_set_fd(ssl_obj, fd) != 1 {
            ssl.SSL_free(ssl_obj);
            return Err(TlsErr { kind: TlsErrKind.Handshake, code: 0 });
        }
    }
    var accepted: bool = false;
    var guard: usize = 0;
    while guard < 100 * 1000 {
        guard = guard + 1;
        var rc: c_int = 0;
        unsafe { rc = ssl.SSL_accept(ssl_obj); }
        if rc == 1 {
            accepted = true;
            break;
        }
        var err: c_int = 0;
        unsafe { err = ssl.SSL_get_error(ssl_obj, rc); }
        if err == 2 || err == 3 { continue; }
        if err == 5 && error.errno() == 4 { continue; }
        unsafe { ssl.SSL_free(ssl_obj); }
        return Err(TlsErr { kind: TlsErrKind.Handshake, code: err as i32 });
    }
    if !accepted {
        unsafe { ssl.SSL_free(ssl_obj); }
        return Err(TlsErr { kind: TlsErrKind.Handshake, code: -1 });
    }
    var alpn_s: text.String = text.String.new();
    var data: ptr const c_uchar = null;
    var len: c_uint = 0;
    unsafe {
        ssl.SSL_get0_alpn_selected(ssl_obj, ^data as ptr ptr const c_uchar, ^len as ptr c_uint);
    }
    if len > 0 && data != null {
        const sl: []u8 = unsafe { sc_slice_from_raw_u8(data as ptr const u8, len as usize) };
        alpn_s = text.String.from_bytes(sl);
    }
    const ssl_v: ptr void = unsafe { ssl_obj as ptr void };
    return Ok(TlsStream { ssl_obj: ssl_v, stream: Some(s), alpn_name: alpn_s });
}

pub fn TlsStream.set_timeouts(self: ^TlsStream, read_ms: u64, write_ms: u64) -> void {
    match &self.stream {
        Some(s) => {
            const _ = s.set_read_timeout(Option.Some(read_ms));
            const _ = s.set_write_timeout(Option.Some(write_ms));
        }
        None => { }
    }
}

pub fn TlsStream.alpn(a: lifetime, self: ref(a, TlsStream)) -> str(a) {
    return self.alpn_name.as_str();
}

pub fn TlsStream.read(self: ^TlsStream, buf: ^[]u8) -> Result(usize, rw.IoErr) {
    const cap: usize = buf.len;
    if cap == 0 { return Ok(0); }
    const n: c_int = if cap > MAX_IO_CHUNK { MAX_IO_CHUNK as c_int } else { cap as c_int };
    var rc: c_int = 0;
    unsafe {
        rc = ssl.SSL_read(self.ssl_obj as ptr ssl.SSL, raw_ptr(buf) as ptr void, n);
    }
    if rc > 0 { return Ok(rc as usize); }
    const err: rw.IoErr = map_ssl_error(self.ssl_obj, rc);
    if err.kind == rw.IoErrKind.UnexpectedEof { return Ok(0); }
    return Err(err);
}

pub fn TlsStream.write(self: ^TlsStream, data: []u8) -> Result(usize, rw.IoErr) {
    if data.len == 0 { return Ok(0); }
    const n: c_int = if data.len > MAX_IO_CHUNK { MAX_IO_CHUNK as c_int } else { data.len as c_int };
    var rc: c_int = 0;
    unsafe {
        rc = ssl.SSL_write(self.ssl_obj as ptr ssl.SSL, raw_ptr(data) as ptr const void, n);
    }
    if rc > 0 { return Ok(rc as usize); }
    return Err(map_ssl_error(self.ssl_obj, rc));
}

pub fn TlsStream.write_str(self: ^TlsStream, s: str) -> Result(void, rw.IoErr) {
    var off: usize = 0;
    while off < s.len {
        const part: text.String = text.String.from_str(s[off..s.len]);
        const n: usize = match self.write(part.as_bytes()) {
            Ok(v) => { v }
            Err(e) => { return Err(e); }
        };
        if n == 0 { return Err(io_err(rw.IoErrKind.BrokenPipe, 0)); }
        off = off + n;
    }
    return Ok();
}

pub fn TlsStream.peer_addr(self: &TlsStream) -> Result(net.SocketAddr, rw.IoErr) {
    match &self.stream {
        Some(s) => { return s.peer_addr(); }
        None => { return Err(io_err(rw.IoErrKind.Other, 0)); }
    }
}

pub fn TlsStream.shutdown(self: ^TlsStream) -> void {
    if self.ssl_obj != null {
        unsafe { const _ = ssl.SSL_shutdown(self.ssl_obj as ptr ssl.SSL); }
    }
}

pub fn tls_stream_drop(self: ^TlsStream) -> void {
    if self.ssl_obj != null {
        unsafe {
            const _ = ssl.SSL_shutdown(self.ssl_obj as ptr ssl.SSL);
            ssl.SSL_free(self.ssl_obj as ptr ssl.SSL);
        }
        self.ssl_obj = null;
    }
    const sopt: Option(net.TcpStream) = take(^self.stream);
    match sopt {
        Some(s) => { drop(s); }
        None => { }
    }
}

satisfy Drop(TlsStream) { const drop = tls_stream_drop; }

pub fn tls_tr_read(self: mut(TlsStream), buf: ^[]u8) -> Result(usize, rw.IoErr) {
    return self.read(buf);
}

pub fn tls_tr_write(self: mut(TlsStream), data: []u8) -> Result(usize, rw.IoErr) {
    return self.write(data);
}

pub fn tls_tr_write_str(self: mut(TlsStream), s: str) -> Result(void, rw.IoErr) {
    return self.write_str(s);
}

satisfy tr.Transport(TlsStream) {
    const tr_read = tls_tr_read;
    const tr_write = tls_tr_write;
    const tr_write_str = tls_tr_write_str;
}
