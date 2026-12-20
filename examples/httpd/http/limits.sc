// http/limits.sc: bounded limits, timeouts, and shared HTTP error kinds.
// 100% safe SafeC.

pub const DEFAULT_MAX_REQUEST_LINE: usize = 8192;
pub const DEFAULT_MAX_HEADER_BYTES: usize = 16384;
pub const DEFAULT_MAX_HEADERS: usize = 100;
pub const DEFAULT_MAX_BODY_BYTES: usize = 1024 * 1024;
pub const DEFAULT_MAX_CONNECTIONS: usize = 64;
pub const DEFAULT_WORKERS: usize = 4;
pub const DEFAULT_IDLE_TIMEOUT_MS: u64 = 5000;
pub const DEFAULT_READ_TIMEOUT_MS: u64 = 5000;
pub const DEFAULT_WRITE_TIMEOUT_MS: u64 = 5000;
pub const DEFAULT_REQUEST_TIMEOUT_MS: u64 = 10000;
pub const DEFAULT_MAX_STREAMS: usize = 128;
pub const DEFAULT_MAX_STATIC_BYTES: u64 = 16777216;
pub const DEFAULT_SHUTDOWN_GRACE_MS: u64 = 2000;

pub struct Limits {
    pub max_request_line: usize,
    pub max_header_bytes: usize,
    pub max_headers: usize,
    pub max_body_bytes: usize,
    pub max_connections: usize,
    pub workers: usize,
    pub idle_timeout_ms: u64,
    pub read_timeout_ms: u64,
    pub write_timeout_ms: u64,
    pub request_timeout_ms: u64,
    pub max_streams: usize,
    pub max_static_bytes: u64,
    pub shutdown_grace_ms: u64,
}

pub fn Limits.defaults() -> Limits {
    return Limits {
        max_request_line: DEFAULT_MAX_REQUEST_LINE,
        max_header_bytes: DEFAULT_MAX_HEADER_BYTES,
        max_headers: DEFAULT_MAX_HEADERS,
        max_body_bytes: DEFAULT_MAX_BODY_BYTES,
        max_connections: DEFAULT_MAX_CONNECTIONS,
        workers: DEFAULT_WORKERS,
        idle_timeout_ms: DEFAULT_IDLE_TIMEOUT_MS,
        read_timeout_ms: DEFAULT_READ_TIMEOUT_MS,
        write_timeout_ms: DEFAULT_WRITE_TIMEOUT_MS,
        request_timeout_ms: DEFAULT_REQUEST_TIMEOUT_MS,
        max_streams: DEFAULT_MAX_STREAMS,
        max_static_bytes: DEFAULT_MAX_STATIC_BYTES,
        shutdown_grace_ms: DEFAULT_SHUTDOWN_GRACE_MS,
    };
}

// Parse error kinds for HTTP/1.1 request parsing. Each maps to a status code.
pub enum HttpErrKind {
    Incomplete,
    ConnectionClosed,
    BadRequest,
    HeaderTooLarge,
    LineTooLong,
    TooManyHeaders,
    UnsupportedVersion,
    UnsupportedTransferEncoding,
    BadContentLength,
    ConflictingFraming,
    BodyTooLarge,
    BadChunk,
    Io,
}

pub struct HttpErr {
    pub kind: HttpErrKind,
    pub os: i32,
}

pub fn HttpErr.status(self: &HttpErr) -> u16 {
    match self.kind {
        HttpErrKind.Incomplete        => { return 400; }
        HttpErrKind.ConnectionClosed  => { return 400; }
        HttpErrKind.BadRequest        => { return 400; }
        HttpErrKind.HeaderTooLarge    => { return 431; }
        HttpErrKind.LineTooLong       => { return 414; }
        HttpErrKind.TooManyHeaders    => { return 431; }
        HttpErrKind.UnsupportedVersion => { return 505; }
        HttpErrKind.UnsupportedTransferEncoding => { return 501; }
        HttpErrKind.BadContentLength  => { return 400; }
        HttpErrKind.ConflictingFraming => { return 400; }
        HttpErrKind.BodyTooLarge      => { return 413; }
        HttpErrKind.BadChunk          => { return 400; }
        HttpErrKind.Io                => { return 500; }
    }
}

pub fn HttpErr.message(self: &HttpErr) -> str(static) {
    match self.kind {
        HttpErrKind.Incomplete        => { return "incomplete request"; }
        HttpErrKind.ConnectionClosed  => { return "connection closed"; }
        HttpErrKind.BadRequest        => { return "malformed request"; }
        HttpErrKind.HeaderTooLarge    => { return "header block too large"; }
        HttpErrKind.LineTooLong       => { return "request line too long"; }
        HttpErrKind.TooManyHeaders    => { return "too many headers"; }
        HttpErrKind.UnsupportedVersion => { return "unsupported HTTP version"; }
        HttpErrKind.UnsupportedTransferEncoding => { return "unsupported transfer encoding"; }
        HttpErrKind.BadContentLength  => { return "invalid content length"; }
        HttpErrKind.ConflictingFraming => { return "conflicting message framing"; }
        HttpErrKind.BodyTooLarge      => { return "request body too large"; }
        HttpErrKind.BadChunk          => { return "malformed chunked body"; }
        HttpErrKind.Io                => { return "i/o error"; }
    }
}
