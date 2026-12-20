// http/response.sc: shared Response model and HTTP/1.1 serialization.
// 100% safe SafeC: no unsafe, no raw pointers, no foreign calls.
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use reqm = include("http/request.sc");
use chunked = include("http/chunked.sc");
use u = include("http/util.sc");

pub struct Response {
    pub status: u16,
    pub headers: vec.Vec(reqm.Header),
    pub body: text.String,
    pub chunked: bool,
    pub close: bool,
}

pub fn Response.new(status: u16) -> Response {
    return Response {
        status: status,
        headers: vec.Vec.new(),
        body: text.String.new(),
        chunked: false,
        close: false,
    };
}

pub fn Response.empty(status: u16) -> Response {
    return Response.new(status);
}

pub fn Response.text(status: u16, body: str) -> Response {
    var r: Response = Response.new(status);
    r.body = text.String.from_str(body);
    r.set_header("Content-Type", "text/plain; charset=utf-8");
    return r;
}

pub fn Response.html(status: u16, body: str) -> Response {
    var r: Response = Response.new(status);
    r.body = text.String.from_str(body);
    r.set_header("Content-Type", "text/html; charset=utf-8");
    return r;
}

pub fn Response.json(status: u16, body: str) -> Response {
    var r: Response = Response.new(status);
    r.body = text.String.from_str(body);
    r.set_header("Content-Type", "application/json");
    return r;
}

pub fn Response.set_header(self: ^Response, name: str, value: str) -> void {
    self.headers.push(reqm.Header {
        name: text.String.from_str(name),
        value: text.String.from_str(value),
    });
}

pub fn Response.set_body(self: ^Response, body: str) -> void {
    self.body = text.String.from_str(body);
}

pub fn Response.set_json(self: ^Response, body: str) -> void {
    self.body = text.String.from_str(body);
    self.set_header("Content-Type", "application/json");
}

pub fn status_text(code: u16) -> str(static) {
    if code == 200 { return "OK"; }
    if code == 201 { return "Created"; }
    if code == 204 { return "No Content"; }
    if code == 206 { return "Partial Content"; }
    if code == 301 { return "Moved Permanently"; }
    if code == 304 { return "Not Modified"; }
    if code == 400 { return "Bad Request"; }
    if code == 403 { return "Forbidden"; }
    if code == 404 { return "Not Found"; }
    if code == 405 { return "Method Not Allowed"; }
    if code == 408 { return "Request Timeout"; }
    if code == 409 { return "Conflict"; }
    if code == 411 { return "Length Required"; }
    if code == 413 { return "Payload Too Large"; }
    if code == 414 { return "URI Too Long"; }
    if code == 415 { return "Unsupported Media Type"; }
    if code == 431 { return "Request Header Fields Too Large"; }
    if code == 500 { return "Internal Server Error"; }
    if code == 501 { return "Not Implemented"; }
    if code == 504 { return "Gateway Timeout"; }
    if code == 503 { return "Service Unavailable"; }
    if code == 505 { return "HTTP Version Not Supported"; }
    return "Unknown";
}

fn is_managed_header(name: str) -> bool {
    return u.str_eq_nocase(name, "content-length")
        || u.str_eq_nocase(name, "transfer-encoding")
        || u.str_eq_nocase(name, "connection");
}

// Serialize a response to bytes for HTTP/1.1. The body is omitted for HEAD
// requests but Content-Length still reports the representation size.
pub fn serialize(resp: &Response, req_method: str, keep_alive: bool, out: ^text.String) -> void {
    const is_head: bool = u.str_eq_nocase(req_method, "HEAD");
    out.push_str("HTTP/1.1 ");
    u.append_u64(out, resp.status as u64);
    out.push_str(" ");
    out.push_str(status_text(resp.status));
    out.push_str("\r\n");
    var i: usize = 0;
    while i < resp.headers.len() {
        const h: &reqm.Header = resp.headers.get_ref(i);
        if !is_managed_header(h.name.as_str()) {
            out.push_str(h.name.as_str());
            out.push_str(": ");
            out.push_str(h.value.as_str());
            out.push_str("\r\n");
        }
        i = i + 1;
    }
    if resp.chunked {
        out.push_str("Transfer-Encoding: chunked\r\n");
    } else {
        out.push_str("Content-Length: ");
        u.append_u64(out, resp.body.len() as u64);
        out.push_str("\r\n");
    }
    if resp.close || !keep_alive {
        out.push_str("Connection: close\r\n");
    } else {
        out.push_str("Connection: keep-alive\r\n");
    }
    out.push_str("\r\n");
    if !is_head {
        if resp.chunked {
            if resp.body.len() > 0 {
                chunked.encode_chunk(out, resp.body.as_bytes());
            }
            chunked.encode_end(out);
        } else {
            out.push_str(resp.body.as_str());
        }
    }
}

pub fn continue_response() -> str(static) {
    return "HTTP/1.1 100 Continue\r\n\r\n";
}

pub fn error_response(status: u16, msg: str) -> Response {
    var r: Response = Response.text(status, msg);
    r.close = true;
    return r;
}
