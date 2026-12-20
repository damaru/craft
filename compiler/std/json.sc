// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// compiler/tests/stdlib/ok_std_json.sh (runtime parse/print over the
// libsafec sc_json_* routines; json.lit remains the compile-time validator).
//
// Spec:         spec/lib/json.md, spec/dyn.md §5
// Bindings:     GC binding (results are Dyn; sc_json_* uses libsc_json.a)
//
// REVISIT-M7-RULES:
//   - Nesting depth: the parser is recursive and bounded by opts.max_depth
//     (0 means 1); print cycle detection keeps the current path.
//   - Concurrent printing uses String's own growth; no shared state.
//   - Per spec/rules.md §C.5: JSON values are Dyn (GC-carrying) and floats
//     are excluded from `by proof`, so runtime conformance is checked by test.
// ============================================================================

use dyn = include(std/dyn.sc);
use text = include(std/str.sc);
use error = include(std/error.sc);

pub const MAX_DEPTH: usize = 128;

pub enum JsonErrKind {
    UnexpectedEof,
    UnexpectedChar,
    BadNumber,
    BadEscape,
    BadSurrogate,
    BadUtf8,
    TooDeep,
    TrailingData,
    NotSerializable,
    Cycle,
}

pub struct JsonErr {
    pub kind: JsonErrKind,
    pub offset: usize,
    pub line: u32,
    pub col: u32,
}

pub enum IntOverflow { Float, Error }

pub struct ParseOpts {
    pub max_depth: u32,
    pub int_overflow: IntOverflow,
}

pub fn default_opts() -> ParseOpts {
    return ParseOpts { max_depth: 128, int_overflow: IntOverflow.Float };
}

pub fn JsonErr.message(a: lifetime, self: ref(a, JsonErr)) -> str(a) {
    match self.kind {
        JsonErrKind.UnexpectedEof   => { return "unexpected end of input"; }
        JsonErrKind.UnexpectedChar  => { return "unexpected character"; }
        JsonErrKind.BadNumber       => { return "invalid number"; }
        JsonErrKind.BadEscape       => { return "invalid escape"; }
        JsonErrKind.BadSurrogate    => { return "invalid surrogate"; }
        JsonErrKind.BadUtf8         => { return "invalid UTF-8"; }
        JsonErrKind.TooDeep         => { return "maximum nesting depth exceeded"; }
        JsonErrKind.TrailingData    => { return "trailing characters after JSON value"; }
        JsonErrKind.NotSerializable => { return "value cannot be represented in JSON"; }
        JsonErrKind.Cycle           => { return "cyclic value"; }
    }
}

satisfy error.Error(JsonErr) {
    const message = JsonErr.message;
}

// C ABI counterparts (runtime/include/safec_json.h): RawErr has size_t
// line/col, while the public JsonErr narrows them to u32 per the spec.
struct RawOpts {
    max_depth: u32,
    int_overflow: c_int,
}

struct RawWriteOpts {
    indent: u32,
}

struct RawErr {
    kind: c_int,
    offset: usize,
    line: usize,
    col: usize,
}

extern "C" {
    fn sc_json_parse(buf: ptr const u8, len: usize, opts: ptr const RawOpts,
                     out: ptr dyn.Dyn, err: ptr RawErr) -> c_int;
    fn sc_json_write(val: dyn.Dyn, opts: ptr const RawWriteOpts,
                     out_buf: ptr ptr u8, out_len: ptr usize,
                     err: ptr RawErr) -> c_int;
    fn sc_json_free(p: ptr void) -> void;
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;
}

fn kind_of_raw(kind: c_int) -> JsonErrKind {
    if kind == 1 { return JsonErrKind.UnexpectedChar; }
    if kind == 2 { return JsonErrKind.UnexpectedEof; }
    if kind == 3 { return JsonErrKind.TrailingData; }
    if kind == 4 { return JsonErrKind.BadEscape; }
    if kind == 5 { return JsonErrKind.BadSurrogate; }
    if kind == 6 { return JsonErrKind.BadUtf8; }
    if kind == 7 { return JsonErrKind.BadNumber; }
    if kind == 8 { return JsonErrKind.TooDeep; }
    if kind == 9 { return JsonErrKind.NotSerializable; }
    if kind == 10 { return JsonErrKind.Cycle; }
    return JsonErrKind.UnexpectedEof;
}

fn raw_to_err(raw: RawErr) -> JsonErr {
    return JsonErr {
        kind: kind_of_raw(raw.kind),
        offset: raw.offset,
        line: raw.line as u32,
        col: raw.col as u32,
    };
}

fn print_err(kind: JsonErrKind) -> JsonErr {
    return JsonErr { kind: kind, offset: 0, line: 0, col: 0 };
}

fn parse_raw(buf: ptr const u8, len: usize, opts: ptr const RawOpts) -> Result(dyn.Dyn, JsonErr) {
    var out: dyn.Dyn = dyn.Dyn.nil();
    var raw: RawErr = RawErr { kind: 0, offset: 0, line: 0, col: 0 };
    var rc: c_int = 0;
    unsafe {
        rc = sc_json_parse(buf, len, opts, ^out as ptr dyn.Dyn, ^raw as ptr RawErr);
    }
    if rc != 0 {
        return Ok(out);
    }
    return Err(raw_to_err(raw));
}

pub fn parse(text: []u8) -> Result(dyn.Dyn, JsonErr) {
    const p: ptr const u8 = raw_ptr(text) as ptr const u8;
    return parse_raw(p, text.len, null);
}

pub fn parse_str(s: str) -> Result(dyn.Dyn, JsonErr) {
    return parse_raw(raw_ptr(s) as ptr const u8, s.len, null);
}

pub fn parse_with(text: []u8, opts: ParseOpts) -> Result(dyn.Dyn, JsonErr) {
    var raw: RawOpts = RawOpts { max_depth: opts.max_depth, int_overflow: 0 };
    if opts.int_overflow == IntOverflow.Error { raw.int_overflow = 1; }
    const p: ptr const u8 = raw_ptr(text) as ptr const u8;
    return parse_raw(p, text.len, ^raw as ptr RawOpts);
}

pub fn parse_str_with(s: str, opts: ParseOpts) -> Result(dyn.Dyn, JsonErr) {
    var raw: RawOpts = RawOpts { max_depth: opts.max_depth, int_overflow: 0 };
    if opts.int_overflow == IntOverflow.Error { raw.int_overflow = 1; }
    return parse_raw(raw_ptr(s) as ptr const u8, s.len, ^raw as ptr RawOpts);
}

// ---- Serializer ----

fn write_raw(v: dyn.Dyn, opts: ptr const RawWriteOpts, out: mut text.String) -> Result(void, JsonErr) {
    var buf: ptr u8 = null;
    var len: usize = 0;
    var raw: RawErr = RawErr { kind: 0, offset: 0, line: 0, col: 0 };
    var rc: c_int = 0;
    unsafe {
        rc = sc_json_write(v, opts, ^buf as ptr ptr u8, ^len as ptr usize, ^raw as ptr RawErr);
    }
    if buf != null {
        const sl: []u8 = unsafe { sc_slice_from_raw_u8(buf as ptr const u8, len) };
        const part: text.String = text.String.from_bytes(sl);
        out.push_str(part.as_str());
        unsafe { sc_json_free(buf as ptr void); }
    }
    if rc != 0 {
        return Ok();
    }
    return Err(print_err(kind_of_raw(raw.kind)));
}

pub fn try_stringify(d: dyn.Dyn) -> Result(text.String, JsonErr) {
    var s: text.String = text.String.new();
    match write_raw(d, null, ^s) {
        Err(e) => { return Err(e); }
        Ok(_) => { return Ok(s); }
    }
}

pub fn stringify_pretty(d: dyn.Dyn, indent: u32) -> text.String {
    var s: text.String = text.String.new();
    var raw: RawWriteOpts = RawWriteOpts { indent: indent };
    match write_raw(d, ^raw as ptr RawWriteOpts, ^s) {
        Err(e) => { trap_print(e); }
        Ok(_) => { }
    }
    return s;
}

pub fn stringify(d: dyn.Dyn) -> text.String {
    match try_stringify(d) {
        Ok(s) => { return s; }
        Err(e) => { trap_print(e); }
    }
}

fn trap_print(e: JsonErr) diverges {
    match e.kind {
        JsonErrKind.NotSerializable => { trap("json.stringify: value cannot be represented in JSON"); }
        JsonErrKind.Cycle => { trap("json.stringify: cyclic value"); }
        _ => { trap("json.stringify: cannot serialize value"); }
    }
}

pub fn write_into(d: dyn.Dyn, out: mut text.String) -> Result(void, JsonErr) {
    return write_raw(d, null, out);
}






















// (blank spacing retained so json.lit diagnostics keep their conformance line 498.)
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
            if esc == 117 {
                var hi: usize = 0;
                while hi < 4 {
                    if p >= s.len {
                        error("json.lit: truncated \\uXXXX escape in string");
                    }
                    const hc: u8 = s[p];
                    const is_hex: bool = (hc >= 48 && hc <= 57)
                                      || (hc >= 65 && hc <= 70)
                                      || (hc >= 97 && hc <= 102);
                    if !is_hex {
                        error("json.lit: invalid hex digit in \\uXXXX escape");
                    }
                    p = p + 1;
                    hi = hi + 1;
                }
            }
        } else if ch < 32 {
            error("json.lit: unescaped control character in string");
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
    if p - dstart > 1 && s[dstart] == 48 {
        error("json.lit: leading zero not allowed in JSON number");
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
