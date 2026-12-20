// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/json.md, and runtime-tested once M7/M8/M10 land.
//
// REVISIT-M7-RULES:
//   - Nesting-depth bound: requires(depth <= MAX_DEPTH) and
//     decreases(MAX_DEPTH - depth) for parser recursion termination.
//   - String escaping / unescaping round-trip:
//       theorem json_str_roundtrip(s: str) -> ... by test(sample(128))
//   - Parser cursor monotonicity: every token step advances pos <= src.len.
// ============================================================================

use dyn = include(std/dyn.sc);
use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use text = include(std/str.sc);
use error = include(std/error.sc);

pub const MAX_DEPTH: usize = 128;

pub enum JsonErrKind {
    UnexpectedEof,
    UnexpectedChar,
    InvalidNumber,
    InvalidEscape,
    MaxDepthExceeded,
    TrailingTokens,
}

pub struct JsonErr {
    pub kind: JsonErrKind,
    pub pos: usize,
}

pub fn JsonErr.message(self: &JsonErr) -> str(static) {
    match self.kind {
        JsonErrKind.UnexpectedEof    => { return "unexpected end of JSON input"; }
        JsonErrKind.UnexpectedChar   => { return "unexpected character in JSON"; }
        JsonErrKind.InvalidNumber    => { return "invalid JSON number"; }
        JsonErrKind.InvalidEscape    => { return "invalid JSON string escape"; }
        JsonErrKind.MaxDepthExceeded => { return "JSON maximum nesting depth exceeded"; }
        JsonErrKind.TrailingTokens   => { return "trailing characters after JSON value"; }
    }
}

satisfy error.Error(JsonErr) {
    const message = JsonErr.message;
}

// ---- Recursive-descent parser ----

struct Parser(a: lifetime) {
    src: str(a),
    pos: usize,
}

fn is_ws(c: u8) -> bool {
    return c == 32 || c == 9 || c == 10 || c == 13;
}

fn skip_ws(a: lifetime, p: ^Parser(a)) -> void {
    while p.pos < p.src.len && is_ws(p.src[p.pos]) {
        p.pos = p.pos + 1;
    }
}

fn match_lit(a: lifetime, p: ^Parser(a), lit: str) -> bool {
    if p.pos + lit.len > p.src.len { return false; }
    var i: usize = 0;
    while i < lit.len {
        if p.src[p.pos + i] != lit[i] { return false; }
        i = i + 1;
    }
    p.pos = p.pos + lit.len;
    return true;
}

fn parse_string(a: lifetime, p: ^Parser(a)) -> Result(text.String, JsonErr) {
    if p.pos >= p.src.len || p.src[p.pos] != 34 {
        return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
    }
    p.pos = p.pos + 1;
    var out: text.String = text.String.new();
    while p.pos < p.src.len {
        const ch: u8 = p.src[p.pos];
        p.pos = p.pos + 1;
        if ch == 34 {
            return Ok(out);
        }
        if ch == 92 {
            if p.pos >= p.src.len {
                return Err(JsonErr { kind: JsonErrKind.UnexpectedEof, pos: p.pos });
            }
            const esc: u8 = p.src[p.pos];
            p.pos = p.pos + 1;
            if esc == 34 { out.push_byte(34); }
            else if esc == 92 { out.push_byte(92); }
            else if esc == 47 { out.push_byte(47); }
            else if esc == 110 { out.push_byte(10); }
            else if esc == 114 { out.push_byte(13); }
            else if esc == 116 { out.push_byte(9); }
            else if esc == 98 { out.push_byte(8); }
            else if esc == 102 { out.push_byte(12); }
            else { return Err(JsonErr { kind: JsonErrKind.InvalidEscape, pos: p.pos - 1 }); }
        } else {
            out.push_byte(ch);
        }
    }
    return Err(JsonErr { kind: JsonErrKind.UnexpectedEof, pos: p.pos });
}

fn parse_int(a: lifetime, p: ^Parser(a)) -> Result(dyn.Dyn, JsonErr) {
    var neg: bool = false;
    if p.pos < p.src.len && p.src[p.pos] == 45 {
        neg = true;
        p.pos = p.pos + 1;
    }
    var val: i64 = 0;
    var digits: usize = 0;
    while p.pos < p.src.len {
        const ch: u8 = p.src[p.pos];
        if ch < 48 || ch > 57 { break; }
        val = val * 10 + ((ch - 48) as i64);
        digits = digits + 1;
        p.pos = p.pos + 1;
    }
    if digits == 0 {
        return Err(JsonErr { kind: JsonErrKind.InvalidNumber, pos: p.pos });
    }
    if neg { val = 0 - val; }
    return Ok(dyn.Dyn.from_i64(val));
}

// TODO(M7-RULES): requires(depth <= MAX_DEPTH), decreases(MAX_DEPTH - depth).
fn parse_value(a: lifetime, p: ^Parser(a), depth: usize) -> Result(dyn.Dyn, JsonErr) {
    if depth > MAX_DEPTH {
        return Err(JsonErr { kind: JsonErrKind.MaxDepthExceeded, pos: p.pos });
    }
    skip_ws(p);
    if p.pos >= p.src.len {
        return Err(JsonErr { kind: JsonErrKind.UnexpectedEof, pos: p.pos });
    }
    const ch: u8 = p.src[p.pos];
    if ch == 110 {
        if match_lit(p, "null") { return Ok(dyn.Dyn.nil()); }
        return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
    }
    if ch == 116 {
        if match_lit(p, "true") { return Ok(dyn.Dyn.from_bool(true)); }
        return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
    }
    if ch == 102 {
        if match_lit(p, "false") { return Ok(dyn.Dyn.from_bool(false)); }
        return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
    }
    if ch == 34 {
        match parse_string(p) {
            Err(e) => { return Err(e); }
            Ok(s) => { return Ok(dyn.Dyn.str_copy(s.as_str())); }
        }
    }
    if ch == 91 {
        p.pos = p.pos + 1;
        const list: dyn.DynList = dyn.DynList.new();
        skip_ws(p);
        if p.pos < p.src.len && p.src[p.pos] == 93 {
            p.pos = p.pos + 1;
            return Ok(list.to_dyn());
        }
        while true {
            match parse_value(p, depth + 1) {
                Err(e) => { return Err(e); }
                Ok(v) => { list.push(v); }
            }
            skip_ws(p);
            if p.pos >= p.src.len {
                return Err(JsonErr { kind: JsonErrKind.UnexpectedEof, pos: p.pos });
            }
            if p.src[p.pos] == 93 {
                p.pos = p.pos + 1;
                return Ok(list.to_dyn());
            }
            if p.src[p.pos] != 44 {
                return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
            }
            p.pos = p.pos + 1;
        }
    }
    if ch == 123 {
        p.pos = p.pos + 1;
        const obj: dyn.DynMap = dyn.DynMap.new();
        skip_ws(p);
        if p.pos < p.src.len && p.src[p.pos] == 125 {
            p.pos = p.pos + 1;
            return Ok(obj.to_dyn());
        }
        while true {
            skip_ws(p);
            var key: text.String = text.String.new();
            match parse_string(p) {
                Err(e) => { return Err(e); }
                Ok(ks) => { key = ks; }
            }
            skip_ws(p);
            if p.pos >= p.src.len || p.src[p.pos] != 58 {
                return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
            }
            p.pos = p.pos + 1;
            match parse_value(p, depth + 1) {
                Err(e) => { return Err(e); }
                Ok(v) => { obj.set(key.as_str(), v); }
            }
            skip_ws(p);
            if p.pos >= p.src.len {
                return Err(JsonErr { kind: JsonErrKind.UnexpectedEof, pos: p.pos });
            }
            if p.src[p.pos] == 125 {
                p.pos = p.pos + 1;
                return Ok(obj.to_dyn());
            }
            if p.src[p.pos] != 44 {
                return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
            }
            p.pos = p.pos + 1;
        }
    }
    if ch == 45 || (ch >= 48 && ch <= 57) {
        return parse_int(p);
    }
    return Err(JsonErr { kind: JsonErrKind.UnexpectedChar, pos: p.pos });
}

pub fn parse(s: str) -> Result(dyn.Dyn, JsonErr) {
    var p: Parser(_) = Parser { src: s, pos: 0 };
    var val: dyn.Dyn = dyn.Dyn.nil();
    match parse_value(^p, 0) {
        Err(e) => { return Err(e); }
        Ok(v) => { val = v; }
    }
    skip_ws(^p);
    if p.pos != p.src.len {
        return Err(JsonErr { kind: JsonErrKind.TrailingTokens, pos: p.pos });
    }
    return Ok(val);
}

// ---- Serializer ----

// TODO(M7-RULES): theorem json_str_roundtrip by test(sample(128)).
fn write_escaped(a: lifetime, f: ^fmt.Formatter(a), s: str) -> Result(void, fmt.FmtErr) {
    match f.write_str("\"") { Err(e) => { return Err(e); } Ok(_) => { } }
    var i: usize = 0;
    while i < s.len {
        const ch: u8 = s[i];
        if ch == 34 { match f.write_str("\\\"") { Err(e) => { return Err(e); } Ok(_) => { } } }
        else if ch == 92 { match f.write_str("\\\\") { Err(e) => { return Err(e); } Ok(_) => { } } }
        else if ch == 10 { match f.write_str("\\n") { Err(e) => { return Err(e); } Ok(_) => { } } }
        else if ch == 13 { match f.write_str("\\r") { Err(e) => { return Err(e); } Ok(_) => { } } }
        else if ch == 9  { match f.write_str("\\t") { Err(e) => { return Err(e); } Ok(_) => { } } }
        else {
            var b: [1]u8;
            b[0] = ch;
            match f.write_bytes(b[0..1]) { Err(e) => { return Err(e); } Ok(_) => { } }
        }
        i = i + 1;
    }
    return f.write_str("\"");
}

// TODO(M7-RULES): requires(depth <= MAX_DEPTH), decreases(MAX_DEPTH - depth).
fn write_val(a: lifetime, f: ^fmt.Formatter(a), v: dyn.Dyn, depth: usize) -> Result(void, fmt.FmtErr) {
    if depth > MAX_DEPTH { return f.write_str("null"); }
    if v.is_null() { return f.write_str("null"); }
    if v.is_bool() {
        match v.as_bool() {
            Ok(b) => {
                if b { return f.write_str("true"); }
                return f.write_str("false");
            }
            Err(_) => { return f.write_str("false"); }
        }
    }
    if v.is_i64() {
        match v.as_i64() {
            Ok(n) => { return fmt.fmt_i64(&n, f); }
            Err(_) => { return f.write_str("0"); }
        }
    }
    if v.is_str() {
        match v.as_str() {
            Ok(s) => { return write_escaped(f, s); }
            Err(_) => { return f.write_str("\"\""); }
        }
    }
    if v.is_list() {
        match v.as_list() {
            Err(_) => { return f.write_str("[]"); }
            Ok(list) => {
                match f.write_str("[") { Err(e) => { return Err(e); } Ok(_) => { } }
                const n: usize = list.len();
                var i: usize = 0;
                while i < n {
                    if i > 0 { match f.write_str(",") { Err(e) => { return Err(e); } Ok(_) => { } } }
                    match list.get(i) {
                        Ok(item) => {
                            match write_val(f, item, depth + 1) { Err(e) => { return Err(e); } Ok(_) => { } }
                        }
                        Err(_) => { }
                    }
                    i = i + 1;
                }
                return f.write_str("]");
            }
        }
    }
    if v.is_map() {
        match v.as_map() {
            Err(_) => { return f.write_str("{}"); }
            Ok(obj) => {
                match f.write_str("{") { Err(e) => { return Err(e); } Ok(_) => { } }
                const n: usize = obj.len();
                var i: usize = 0;
                while i < n {
                    if i > 0 { match f.write_str(",") { Err(e) => { return Err(e); } Ok(_) => { } } }
                    match obj.entry(i) {
                        Some((k, val)) => {
                            match write_escaped(f, k) { Err(e) => { return Err(e); } Ok(_) => { } }
                            match f.write_str(":") { Err(e) => { return Err(e); } Ok(_) => { } }
                            match write_val(f, val, depth + 1) { Err(e) => { return Err(e); } Ok(_) => { } }
                        }
                        None => { }
                    }
                    i = i + 1;
                }
                return f.write_str("}");
            }
        }
    }
    return f.write_str("null");
}

pub fn write_json(W: type, v: dyn.Dyn, w: ^W) -> Result(void, fmt.FmtErr) where rw.Writer(W) {
    var fm = fmt.Formatter.new(w);
    return write_val(^fm, v, 0);
}

pub fn stringify(v: dyn.Dyn) -> text.String {
    var out: text.String = text.String.new();
    const _ = write_json(v, ^out);
    return out;
}

// ---- Compile-time JSON literal validator & constructor (spec/lib/json.md §6.3, Q141) ----

comptime fn ct_ws(c: u8) -> bool {
    return c == 32 || c == 9 || c == 10 || c == 13;
}

comptime fn ct_skip_ws(s: str, pos: usize) -> usize {
    var p: usize = pos;
    while p < s.len && ct_ws(s[p]) {
        p = p + 1;
    }
    return p;
}

comptime fn ct_parse_str(s: str, pos: usize) -> usize {
    if pos >= s.len || s[pos] != 34 {
        error("json.lit: expected '\"'");
    }
    var p: usize = pos + 1;
    while p < s.len {
        const ch: u8 = s[p];
        p = p + 1;
        if ch == 34 {
            return p;
        }
        if ch == 92 {
            if p >= s.len {
                error("json.lit: unterminated escape in string");
            }
            const esc: u8 = s[p];
            p = p + 1;
            if esc != 34 && esc != 92 && esc != 47 && esc != 110
                && esc != 114 && esc != 116 && esc != 98 && esc != 102
                && esc != 117 {
                error("json.lit: invalid escape sequence in string");
            }
        }
    }
    error("json.lit: unterminated string literal");
    return p;
}

comptime fn ct_parse_num(s: str, pos: usize) -> usize {
    var p: usize = pos;
    if p < s.len && s[p] == 45 {
        p = p + 1;
    }
    const dstart: usize = p;
    while p < s.len && s[p] >= 48 && s[p] <= 57 {
        p = p + 1;
    }
    if p == dstart {
        error("json.lit: invalid number");
    }
    if p < s.len && s[p] == 46 {
        p = p + 1;
        const fstart: usize = p;
        while p < s.len && s[p] >= 48 && s[p] <= 57 {
            p = p + 1;
        }
        if p == fstart {
            error("json.lit: invalid fractional number");
        }
    }
    if p < s.len && (s[p] == 101 || s[p] == 69) {
        p = p + 1;
        if p < s.len && (s[p] == 43 || s[p] == 45) {
            p = p + 1;
        }
        const estart: usize = p;
        while p < s.len && s[p] >= 48 && s[p] <= 57 {
            p = p + 1;
        }
        if p == estart {
            error("json.lit: invalid exponent");
        }
    }
    return p;
}

comptime fn ct_parse_val(s: str, pos: usize, depth: usize) -> usize {
    if depth > MAX_DEPTH {
        error("json.lit: maximum nesting depth exceeded");
    }
    var p: usize = ct_skip_ws(s, pos);
    if p >= s.len {
        error("json.lit: unexpected end of JSON input");
    }
    const ch: u8 = s[p];
    if ch == 34 {
        return ct_parse_str(s, p);
    }
    if ch == 123 {
        p = ct_skip_ws(s, p + 1);
        if p < s.len && s[p] == 125 {
            return p + 1;
        }
        while true {
            p = ct_skip_ws(s, p);
            p = ct_parse_str(s, p);
            p = ct_skip_ws(s, p);
            if p >= s.len || s[p] != 58 {
                error("json.lit: expected ':' after object key");
            }
            p = ct_parse_val(s, p + 1, depth + 1);
            p = ct_skip_ws(s, p);
            if p < s.len && s[p] == 44 {
                p = p + 1;
            } else if p < s.len && s[p] == 125 {
                return p + 1;
            } else {
                error("json.lit: expected ',' or '}' in object");
            }
        }
    }
    if ch == 91 {
        p = ct_skip_ws(s, p + 1);
        if p < s.len && s[p] == 93 {
            return p + 1;
        }
        while true {
            p = ct_parse_val(s, p, depth + 1);
            p = ct_skip_ws(s, p);
            if p < s.len && s[p] == 44 {
                p = p + 1;
            } else if p < s.len && s[p] == 93 {
                return p + 1;
            } else {
                error("json.lit: expected ',' or ']' in array");
            }
        }
    }
    if ch == 116 && p + 4 <= s.len && s[p + 1] == 114 && s[p + 2] == 117 && s[p + 3] == 101 {
        return p + 4;
    }
    if ch == 102 && p + 5 <= s.len && s[p + 1] == 97 && s[p + 2] == 108 && s[p + 3] == 115 && s[p + 4] == 101 {
        return p + 5;
    }
    if ch == 110 && p + 4 <= s.len && s[p + 1] == 117 && s[p + 2] == 108 && s[p + 3] == 108 {
        return p + 4;
    }
    if ch == 45 || (ch >= 48 && ch <= 57) {
        return ct_parse_num(s, p);
    }
    error("json.lit: unexpected character in JSON");
    return p;
}

pub comptime fn lit(src: str) -> str(static) {
    const end: usize = ct_skip_ws(src, ct_parse_val(src, 0, 0));
    if end != src.len {
        error("json.lit: trailing tokens after JSON value");
    }
    return src;
}
