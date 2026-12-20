// http/chunked.sc: bounded HTTP/1.1 chunked transfer codec.
// 100% safe SafeC: slices, arrays, Vec, and explicit bounds checks only.
use text = include(std/str.sc);
use limits = include("http/limits.sc");
use u = include("http/util.sc");

pub struct Decoded {
    pub body: text.String,
    pub consumed: usize,
}

fn find_crlf(buf: []u8, pos0: usize) -> Option(usize) {
    var i: usize = pos0;
    while i + 1 < buf.len {
        if buf[i] == 13 && buf[i + 1] == 10 { return Some(i); }
        i = i + 1;
    }
    return None;
}

fn parse_hex_size(s: []u8) -> Option(usize) {
    // chunk-size [ chunk-ext ] ; extension starts at ';'
    var end: usize = 0;
    while end < s.len && s[end] != 59 { end = end + 1; }
    if end == 0 || end > 16 { return None; }
    var v: u64 = 0;
    var i: usize = 0;
    while i < end {
        const c: u8 = s[i];
        var d: u64 = 0;
        if c >= 48 && c <= 57 { d = (c - 48) as u64; }
        else if c >= 97 && c <= 102 { d = (c - 87) as u64; }
        else if c >= 65 && c <= 70 { d = (c - 55) as u64; }
        else { return None; }
        if v > 1152921504606846975 { return None; }
        v = v * 16 + d;
        i = i + 1;
    }
    if v > 18446744073709551615 { return None; }
    return Some(v as usize);
}

pub fn decode(buf: []u8, max_body: usize) -> Result(Decoded, limits.HttpErr) {
    var out: text.String = text.String.new();
    var pos: usize = 0;
    while true {
        const nl: usize = match find_crlf(buf, pos) {
            Some(i) => { i }
            None => {
                if buf.len - pos > 1024 {
                    return Err(limits.HttpErr { kind: limits.HttpErrKind.BadChunk, os: 0 });
                }
                return Err(limits.HttpErr { kind: limits.HttpErrKind.Incomplete, os: 0 });
            }
        };
        if nl - pos > 1024 {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.BadChunk, os: 0 });
        }
        const size_opt: Option(usize) = parse_hex_size(buf[pos..nl]);
        const chunk_len: usize = match size_opt {
            Some(n) => { n }
            None => { return Err(limits.HttpErr { kind: limits.HttpErrKind.BadChunk, os: 0 }); }
        };
        pos = nl + 2;
        if chunk_len == 0 {
            // Trailer section: zero or more header lines, ending with CRLF.
            while true {
                const tnl: usize = match find_crlf(buf, pos) {
                    Some(i) => { i }
                    None => { return Err(limits.HttpErr { kind: limits.HttpErrKind.Incomplete, os: 0 }); }
                };
                if tnl == pos {
                    return Ok(Decoded { body: out, consumed: tnl + 2 });
                }
                if tnl - pos > 1024 {
                    return Err(limits.HttpErr { kind: limits.HttpErrKind.BadChunk, os: 0 });
                }
                pos = tnl + 2;
            }
        }
        if chunk_len > max_body || out.len() > max_body - chunk_len {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.BodyTooLarge, os: 0 });
        }
        if buf.len - pos < chunk_len + 2 {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.Incomplete, os: 0 });
        }
        var i: usize = 0;
        while i < chunk_len {
            out.push_byte(buf[pos + i]);
            i = i + 1;
        }
        pos = pos + chunk_len;
        if buf[pos] != 13 || buf[pos + 1] != 10 {
            return Err(limits.HttpErr { kind: limits.HttpErrKind.BadChunk, os: 0 });
        }
        pos = pos + 2;
    }
}

pub fn encode_chunk(out: ^text.String, data: []u8) -> void {
    var hex: text.String = text.String.new();
    u.append_hex_u64(^hex, data.len as u64);
    out.push_str(hex.as_str());
    out.push_str("\r\n");
    u.copy_bytes(out, data);
    out.push_str("\r\n");
}

pub fn encode_end(out: ^text.String) -> void {
    out.push_str("0\r\n\r\n");
}
