// regex.sc — safe byte-oriented regex engine for srg (port of ripgrep's regex
// engine subset built on Thompson NFA bytecode + backtracking VM).
//
// Supports: literals, '.', anchors ^ $ \A \z, classes [...], [^...],
// shorthand \d \D \w \W \s \S, \b \B, grouping (capturing, non-capturing,
// named), alternation, quantifiers * + ? {m} {m,} {m,n} and lazy forms,
// escapes \n \t \r \f \v \0 \xHH \u{...}, inline (?i), ASCII/POSIX classes,
// dotall mode, case-insensitive matching, and line anchors for multiline text.
//
// Unicode is handled byte-wise for literals (UTF-8 literals match verbatim);
// '.' advances a full UTF-8 scalar when possible.  Character classes and
// proof-of-concept \p{...} are ASCII approximations (see PORTING-REPORT.md).
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use u = include("util.sc");

const K_EMPTY: u8 = 0;
const K_CHAR: u8 = 1;
const K_ANY: u8 = 2;
const K_ANY_ALL: u8 = 3;
const K_CLASS: u8 = 4;
const K_BOL: u8 = 5;
const K_EOL: u8 = 6;
const K_BOT: u8 = 7;
const K_EOT: u8 = 8;
const K_WB: u8 = 9;
const K_NWB: u8 = 10;
const K_CAT: u8 = 11;
const K_ALT: u8 = 12;
const K_STAR: u8 = 13;
const K_PLUS: u8 = 14;
const K_QUEST: u8 = 15;
const K_REPEAT: u8 = 16;
const K_GROUP: u8 = 17;

const OP_CHAR: u8 = 1;
const OP_ANY: u8 = 2;
const OP_ANY_ALL: u8 = 3;
const OP_CLASS: u8 = 4;
const OP_SPLIT: u8 = 5;
const OP_JMP: u8 = 6;
const OP_MATCH: u8 = 7;
const OP_BOL: u8 = 8;
const OP_EOL: u8 = 9;
const OP_BOT: u8 = 10;
const OP_EOT: u8 = 11;
const OP_WB: u8 = 12;
const OP_NWB: u8 = 13;
const OP_SAVE: u8 = 14;

pub struct Inst {
    pub op: u8,
    pub a: i32,
    pub b: i32,
}

struct Node {
    kind: u8,
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    greedy: bool,
}

pub struct Regex {
    pub prog: vec.Vec(Inst),
    pub cls: vec.Vec(u8),
    pub ngroups: i32,
    pub ic: bool,
    pub dotall: bool,
    names: vec.Vec(text.String),
}

pub struct Span {
    pub found: bool,
    pub s: usize,
    pub e: usize,
}

struct P {
    pat: vec.Vec(u8),
    pos: usize,
    nodes: vec.Vec(Node),
    cls: vec.Vec(u8),
    ngroups: i32,
    names: vec.Vec(text.String),
    ic: bool,
    err: bool,
    emsg: text.String,
}

fn p_new(pat: str, ic: bool, dotall: bool) -> P {
    var bytes: vec.Vec(u8) = vec.Vec.with_capacity(pat.len);
    var i: usize = 0;
    while i < pat.len {
        bytes.push(pat[i]);
        i = i + 1;
    }
    const _ = dotall;
    return P {
        pat: bytes,
        pos: 0,
        nodes: vec.Vec.new(),
        cls: vec.Vec.new(),
        ngroups: 0,
        names: vec.Vec.new(),
        ic: ic,
        err: false,
        emsg: text.String.new(),
    };
}

fn p_fail(st: ^P, msg: str) -> void {
    if !st.err {
        st.err = true;
        st.emsg = text.String.from_str(msg);
    }
}

fn p_len(st: ^P) -> usize {
    return st.pat.len();
}

fn p_peek(st: ^P) -> u8 {
    if st.pos < st.pat.len() { return st.pat.get(st.pos); }
    return 0;
}

fn p_at(st: ^P, idx: usize) -> u8 {
    if idx < st.pat.len() { return st.pat.get(idx); }
    return 0;
}

fn mk_node(st: ^P, kind: u8, a: i32, b: i32, c: i32, d: i32, greedy: bool) -> i32 {
    const idx: i32 = st.nodes.len() as i32;
    st.nodes.push(Node { kind: kind, a: a, b: b, c: c, d: d, greedy: greedy });
    return idx;
}

fn add_range(r: ^vec.Vec(u8), lo: u8, hi: u8) -> void {
    if hi < lo { return; }
    r.push(lo);
    r.push(hi);
}

// kind: 0=\d 1=\w 2=\s 3=posix alpha 4=alnum 5=space 6=punct
fn add_shorthand(r: ^vec.Vec(u8), kind: u8, neg: bool) -> void {
    if !neg {
        if kind == 0 { add_range(r, 48, 57); }
        else if kind == 1 {
            add_range(r, 48, 57);
            add_range(r, 65, 90);
            add_range(r, 95, 95);
            add_range(r, 97, 122);
        } else if kind == 2 {
            add_range(r, 9, 13);
            add_range(r, 32, 32);
        } else if kind == 3 {
            add_range(r, 65, 90);
            add_range(r, 97, 122);
        } else if kind == 4 {
            add_range(r, 48, 57);
            add_range(r, 65, 90);
            add_range(r, 97, 122);
        } else if kind == 5 {
            add_range(r, 9, 13);
            add_range(r, 32, 32);
        } else if kind == 6 {
            add_range(r, 33, 47);
            add_range(r, 58, 64);
            add_range(r, 91, 96);
            add_range(r, 123, 126);
        }
        return;
    }
    // complement of the shorthand set
    if kind == 0 {
        add_range(r, 0, 47);
        add_range(r, 58, 255);
    } else if kind == 1 {
        add_range(r, 0, 47);
        add_range(r, 58, 64);
        add_range(r, 91, 94);
        add_range(r, 96, 96);
        add_range(r, 123, 255);
    } else if kind == 2 {
        add_range(r, 0, 8);
        add_range(r, 14, 31);
        add_range(r, 33, 255);
    } else if kind == 3 {
        add_range(r, 0, 64);
        add_range(r, 91, 96);
        add_range(r, 123, 255);
    } else if kind == 4 {
        add_range(r, 0, 47);
        add_range(r, 58, 64);
        add_range(r, 91, 96);
        add_range(r, 123, 255);
    } else if kind == 5 {
        add_range(r, 0, 8);
        add_range(r, 14, 31);
        add_range(r, 33, 255);
    } else if kind == 6 {
        add_range(r, 0, 32);
        add_range(r, 48, 57);
        add_range(r, 65, 90);
        add_range(r, 97, 122);
        add_range(r, 127, 255);
    }
}

fn hex_val(c: u8) -> i32 {
    if c >= 48 && c <= 57 { return (c - 48) as i32; }
    if c >= 65 && c <= 70 { return (c - 65 + 10) as i32; }
    if c >= 97 && c <= 102 { return (c - 97 + 10) as i32; }
    return -1;
}

fn esc_char(e: u8) -> u8 {
    if e == 110 { return 10; }
    if e == 116 { return 9; }
    if e == 114 { return 13; }
    if e == 102 { return 12; }
    if e == 118 { return 11; }
    if e == 48 { return 0; }
    return e;
}

// Append UTF-8 encoding of codepoint cp to a byte vector.
fn push_utf8(bytes: ^vec.Vec(u8), cp: i32) -> void {
    if cp < 0 { return; }
    if cp <= 127 {
        bytes.push(cp as u8);
    } else if cp <= 2047 {
        bytes.push((192 + (cp >> 6)) as u8);
        bytes.push((128 + ((cp & 63) as i32)) as u8);
    } else if cp <= 65535 {
        bytes.push((224 + (cp >> 12)) as u8);
        bytes.push((128 + (((cp >> 6) & 63) as i32)) as u8);
        bytes.push((128 + ((cp & 63) as i32)) as u8);
    } else {
        bytes.push((240 + (cp >> 18)) as u8);
        bytes.push((128 + (((cp >> 12) & 63) as i32)) as u8);
        bytes.push((128 + (((cp >> 6) & 63) as i32)) as u8);
        bytes.push((128 + ((cp & 63) as i32)) as u8);
    }
}

fn finish_class(st: ^P, neg: bool, ranges: ^vec.Vec(u8)) -> i32 {
    const off: i32 = st.cls.len() as i32;
    st.cls.push(if neg { 1 } else { 0 });
    const nr: usize = ranges.len() / 2;
    st.cls.push((nr & 255) as u8);
    st.cls.push(((nr >> 8) & 255) as u8);
    st.cls.push(((nr >> 16) & 255) as u8);
    st.cls.push(((nr >> 24) & 255) as u8);
    var i: usize = 0;
    while i < ranges.len() {
        st.cls.push(ranges.get(i));
        i = i + 1;
    }
    return off;
}

// Parse one class endpoint; consumes an escape or literal byte.
fn p_class_char(st: ^P) -> u8 {
    const c = p_peek(st);
    st.pos = st.pos + 1;
    if c != 92 { return c; }
    if st.pos >= p_len(st) { return 92; }
    const e = p_peek(st);
    st.pos = st.pos + 1;
    if e == 120 { // \xHH
        const h1 = hex_val(p_peek(st));
        const h2 = hex_val(p_at(st, st.pos + 1));
        if h1 >= 0 && h2 >= 0 {
            st.pos = st.pos + 2;
            return ((h1 * 16 + h2) as u8);
        }
    }
    return esc_char(e);
}

fn p_class(st: ^P) -> i32 {
    var neg: bool = false;
    if p_peek(st) == 94 {
        neg = true;
        st.pos = st.pos + 1;
    }
    var ranges: vec.Vec(u8) = vec.Vec.new();
    var first: bool = true;
    if p_peek(st) == 93 {
        add_range(^ranges, 93, 93);
        st.pos = st.pos + 1;
        first = false;
    }
    while st.pos < p_len(st) {
        const c = p_peek(st);
        if c == 93 && !first { break; }
        first = false;
        if c == 91 && p_at(st, st.pos + 1) == 58 {
            // POSIX class [:name:]
            var j: usize = st.pos + 2;
            var name: text.String = text.String.new();
            while j < p_len(st) && p_at(st, j) != 58 {
                name.push_byte(p_at(st, j));
                j = j + 1;
            }
            if j + 1 < p_len(st) && p_at(st, j) == 58 && p_at(st, j + 1) == 93 {
                const nm: str = name.as_str();
                var kind: u8 = 99;
                if u.bytes_eq(nm, "alpha") { kind = 3; }
                else if u.bytes_eq(nm, "alnum") { kind = 4; }
                else if u.bytes_eq(nm, "digit") { kind = 0; }
                else if u.bytes_eq(nm, "space") { kind = 5; }
                else if u.bytes_eq(nm, "punct") { kind = 6; }
                else if u.bytes_eq(nm, "word") { kind = 1; }
                if kind != 99 {
                    add_shorthand(^ranges, kind, false);
                    st.pos = j + 2;
                    continue;
                }
            }
        }
        if c == 92 {
            const nxt = p_at(st, st.pos + 1);
            if nxt == 100 { add_shorthand(^ranges, 0, false); st.pos = st.pos + 2; continue; }
            if nxt == 68 { add_shorthand(^ranges, 0, true); st.pos = st.pos + 2; continue; }
            if nxt == 119 { add_shorthand(^ranges, 1, false); st.pos = st.pos + 2; continue; }
            if nxt == 87 { add_shorthand(^ranges, 1, true); st.pos = st.pos + 2; continue; }
            if nxt == 115 { add_shorthand(^ranges, 2, false); st.pos = st.pos + 2; continue; }
            if nxt == 83 { add_shorthand(^ranges, 2, true); st.pos = st.pos + 2; continue; }
        }
        const lo = p_class_char(st);
        if p_peek(st) == 45 && p_at(st, st.pos + 1) != 93 && st.pos + 1 < p_len(st) {
            st.pos = st.pos + 1;
            const hi = p_class_char(st);
            if hi < lo {
                p_fail(st, "invalid character range in regex");
            } else {
                add_range(^ranges, lo, hi);
            }
        } else {
            add_range(^ranges, lo, lo);
        }
    }
    if p_peek(st) == 93 { st.pos = st.pos + 1; }
    const off = finish_class(st, neg, ^ranges);
    return mk_node(st, K_CLASS, off, 0, 0, 0, true);
}


fn parse_group_name(st: ^P, close_ch: u8) -> text.String {
    var nm: text.String = text.String.new();
    while st.pos < p_len(st) && p_peek(st) != close_ch {
        nm.push_byte(p_peek(st));
        st.pos = st.pos + 1;
    }
    if p_peek(st) == close_ch { st.pos = st.pos + 1; }
    return nm;
}

fn classify_p(st: ^P, name: str) -> u8 {
    if u.bytes_eq(name, "Any") { return 0; }
    if u.bytes_eq(name, "L") || u.bytes_eq(name, "Letter") { return 1; }
    if u.bytes_eq(name, "Lu") { return 2; }
    if u.bytes_eq(name, "Ll") { return 3; }
    if u.bytes_eq(name, "N") || u.bytes_eq(name, "Nd") || u.bytes_eq(name, "Number") { return 4; }
    if u.bytes_eq(name, "White_Space") || u.bytes_eq(name, "space") { return 5; }
    if u.bytes_eq(name, "P") || u.bytes_eq(name, "Punct") { return 6; }
    return 99;
}

fn p_atom(st: ^P) -> i32 {
    if st.pos >= p_len(st) { return mk_node(st, K_EMPTY, 0, 0, 0, 0, true); }
    const c = p_peek(st);
    if c == 40 { // '('
        st.pos = st.pos + 1;
        var cap: bool = true;
        var gname: text.String = text.String.new();
        var has_name: bool = false;
        if p_peek(st) == 63 { // '?'
            st.pos = st.pos + 1;
            const k = p_peek(st);
            if k == 58 { // '?:' non-capturing
                cap = false;
                st.pos = st.pos + 1;
            } else if k == 80 && p_at(st, st.pos + 1) == 60 { // ?P<name>
                st.pos = st.pos + 2;
                gname = parse_group_name(st, 62);
                has_name = true;
            } else if k == 60 { // ?<name>
                st.pos = st.pos + 1;
                gname = parse_group_name(st, 62);
                has_name = true;
            } else if k == 105 || k == 45 { // inline flags (?i) or (?i:...)
                var enable: bool = k == 105;
                st.pos = st.pos + 1;
                if st.pos < p_len(st) && p_peek(st) == 105 { st.pos = st.pos + 1; }
                if st.pos < p_len(st) && p_peek(st) == 41 {
                    st.pos = st.pos + 1;
                    st.ic = enable;
                    return mk_node(st, K_EMPTY, 0, 0, 0, 0, true);
                }
                if st.pos < p_len(st) && p_peek(st) == 58 {
                    // scoped flag: apply to rest of this group (approximation)
                    st.pos = st.pos + 1;
                    st.ic = enable;
                    cap = false;
                }
            } else {
                // unknown (?...) treat as non-capturing
                cap = false;
            }
        }
        var gidx: i32 = 0;
        if cap {
            st.ngroups = st.ngroups + 1;
            gidx = st.ngroups;
            if has_name { st.names.push(gname); }
            else { st.names.push(text.String.new()); }
        }
        const sub = p_alt(st);
        if p_peek(st) == 41 { st.pos = st.pos + 1; }
        if cap { return mk_node(st, K_GROUP, sub, gidx, 0, 0, true); }
        return sub;
    }
    if c == 91 { // '['
        st.pos = st.pos + 1;
        return p_class(st);
    }
    if c == 46 { // '.'
        st.pos = st.pos + 1;
        return mk_node(st, K_ANY, 0, 0, 0, 0, true);
    }
    if c == 94 { // '^'
        st.pos = st.pos + 1;
        return mk_node(st, K_BOL, 0, 0, 0, 0, true);
    }
    if c == 36 { // '$'
        st.pos = st.pos + 1;
        return mk_node(st, K_EOL, 0, 0, 0, 0, true);
    }
    if c == 92 { // '\'
        st.pos = st.pos + 1;
        if st.pos >= p_len(st) { return mk_node(st, K_CHAR, 92, 0, 0, 0, true); }
        const e = p_peek(st);
        st.pos = st.pos + 1;
        if e == 100 || e == 68 || e == 119 || e == 87 || e == 115 || e == 83 {
            var ranges: vec.Vec(u8) = vec.Vec.new();
            var kind: u8 = 0;
            var neg: bool = false;
            if e == 100 { kind = 0; }
            else if e == 68 { kind = 0; neg = true; }
            else if e == 119 { kind = 1; }
            else if e == 87 { kind = 1; neg = true; }
            else if e == 115 { kind = 2; }
            else { kind = 2; neg = true; }
            add_shorthand(^ranges, kind, neg);
            const off = finish_class(st, false, ^ranges);
            return mk_node(st, K_CLASS, off, 0, 0, 0, true);
        }
        if e == 98 { return mk_node(st, K_WB, 0, 0, 0, 0, true); }
        if e == 66 { return mk_node(st, K_NWB, 0, 0, 0, 0, true); }
        if e == 65 { return mk_node(st, K_BOT, 0, 0, 0, 0, true); }
        if e == 122 || e == 90 { return mk_node(st, K_EOT, 0, 0, 0, 0, true); }
        if e == 120 { // \xHH
            const h1 = hex_val(p_peek(st));
            const h2 = hex_val(p_at(st, st.pos + 1));
            if h1 >= 0 && h2 >= 0 {
                st.pos = st.pos + 2;
                return mk_node(st, K_CHAR, (h1 * 16 + h2) as i32, 0, 0, 0, true);
            }
            return mk_node(st, K_CHAR, 120, 0, 0, 0, true);
        }
        if e == 117 && p_peek(st) == 123 { // \u{XXXX}
            st.pos = st.pos + 1;
            var cp: i32 = 0;
            while st.pos < p_len(st) && p_peek(st) != 125 {
                const hv = hex_val(p_peek(st));
                if hv < 0 { break; }
                cp = cp * 16 + hv;
                st.pos = st.pos + 1;
            }
            if p_peek(st) == 125 { st.pos = st.pos + 1; }
            var bytes: vec.Vec(u8) = vec.Vec.new();
            push_utf8(^bytes, cp);
            var res: i32 = -1;
            var i: usize = 0;
            while i < bytes.len() {
                const ch = mk_node(st, K_CHAR, bytes.get(i) as i32, 0, 0, 0, true);
                if res < 0 { res = ch; } else { res = mk_node(st, K_CAT, res, ch, 0, 0, true); }
                i = i + 1;
            }
            if res < 0 { res = mk_node(st, K_EMPTY, 0, 0, 0, 0, true); }
            return res;
        }
        if e == 112 && p_peek(st) == 123 { // \p{Name}
            st.pos = st.pos + 1;
            const nm = parse_group_name(st, 125);
            const cls_id = classify_p(st, nm.as_str());
            if cls_id == 0 {
                return mk_node(st, K_ANY_ALL, 0, 0, 0, 0, true);
            }
            if cls_id == 99 {
                p_fail(st, "unsupported Unicode property in regex");
                return mk_node(st, K_EMPTY, 0, 0, 0, 0, true);
            }
            var ranges: vec.Vec(u8) = vec.Vec.new();
            var kind: u8 = 0;
            if cls_id == 1 { add_range(^ranges, 65, 90); add_range(^ranges, 97, 122); }
            else if cls_id == 2 { add_range(^ranges, 65, 90); }
            else if cls_id == 3 { add_range(^ranges, 97, 122); }
            else if cls_id == 4 { add_range(^ranges, 48, 57); }
            else if cls_id == 5 { kind = 2; add_shorthand(^ranges, kind, false); }
            else if cls_id == 6 { kind = 6; add_shorthand(^ranges, kind, false); }
            const off = finish_class(st, false, ^ranges);
            return mk_node(st, K_CLASS, off, 0, 0, 0, true);
        }
        return mk_node(st, K_CHAR, esc_char(e) as i32, 0, 0, 0, true);
    }
    st.pos = st.pos + 1;
    return mk_node(st, K_CHAR, c as i32, 0, 0, 0, true);
}

fn p_brace(st: ^P, sub: i32, greedy: bool) -> i32 {
    // at '{'; parse {m}, {m,}, {m,n}
    if st.pos >= p_len(st) || p_peek(st) != 123 { return sub; }
    if st.pos + 1 >= p_len(st) { return sub; }
    const c1 = p_at(st, st.pos + 1);
    if c1 < 48 || c1 > 57 { return sub; }
    st.pos = st.pos + 1;
    var lo: i32 = 0;
    while st.pos < p_len(st) && p_peek(st) >= 48 && p_peek(st) <= 57 {
        lo = lo * 10 + (p_peek(st) - 48) as i32;
        st.pos = st.pos + 1;
    }
    var hi: i32 = lo;
    var unbounded: bool = false;
    if st.pos < p_len(st) && p_peek(st) == 44 {
        st.pos = st.pos + 1;
        if st.pos < p_len(st) && p_peek(st) == 125 {
            unbounded = true;
            hi = -1;
        } else {
            hi = 0;
            while st.pos < p_len(st) && p_peek(st) >= 48 && p_peek(st) <= 57 {
                hi = hi * 10 + (p_peek(st) - 48) as i32;
                st.pos = st.pos + 1;
            }
        }
    }
    if st.pos >= p_len(st) || p_peek(st) != 125 {
        p_fail(st, "unclosed repetition quantifier in regex");
        return sub;
    }
    st.pos = st.pos + 1;
    if lo > 1000 || (hi > 1000) {
        p_fail(st, "repetition count too large in regex");
        return sub;
    }
    if hi >= 0 && hi < lo { p_fail(st, "invalid repetition range in regex"); return sub; }
    return mk_node(st, K_REPEAT, sub, lo, hi, 0, greedy);
}

fn p_piece(st: ^P) -> i32 {
    const atom = p_atom(st);
    if st.pos >= p_len(st) { return atom; }
    var c = p_peek(st);
    if c != 42 && c != 43 && c != 63 && c != 123 { return atom; }
    var greedy: bool = true;
    var node: i32 = atom;
    if c == 42 { st.pos = st.pos + 1; node = mk_node(st, K_STAR, atom, 0, 0, 0, true); }
    else if c == 43 { st.pos = st.pos + 1; node = mk_node(st, K_PLUS, atom, 0, 0, 0, true); }
    else if c == 63 { st.pos = st.pos + 1; node = mk_node(st, K_QUEST, atom, 0, 0, 0, true); }
    else {
        node = p_brace(st, atom, true);
    }
    if st.pos < p_len(st) && p_peek(st) == 63 {
        greedy = false;
        st.pos = st.pos + 1;
        if node != atom {
            st.nodes.get_mut(node as usize).greedy = false;
        }
    }
    return node;
}

fn p_cat(st: ^P) -> i32 {
    var res: i32 = -1;
    while st.pos < p_len(st) {
        const c = p_peek(st);
        if c == 124 || c == 41 { break; }
        const piece = p_piece(st);
        if res < 0 { res = piece; }
        else { res = mk_node(st, K_CAT, res, piece, 0, 0, true); }
    }
    if res < 0 { res = mk_node(st, K_EMPTY, 0, 0, 0, 0, true); }
    return res;
}

fn p_alt(st: ^P) -> i32 {
    var left = p_cat(st);
    while st.pos < p_len(st) && p_peek(st) == 124 {
        st.pos = st.pos + 1;
        const right = p_cat(st);
        left = mk_node(st, K_ALT, left, right, 0, 0, true);
    }
    return left;
}

// ---- bytecode compiler ----

fn emit(out: ^vec.Vec(Inst), op: u8, a: i32, b: i32) -> i32 {
    const idx: i32 = out.len() as i32;
    out.push(Inst { op: op, a: a, b: b });
    return idx;
}

fn patch_holes(out: ^vec.Vec(Inst), holes: ^vec.Vec(i32), target: i32) -> void {
    var i: usize = 0;
    while i < holes.len() {
        const h: i32 = holes.get(i);
        const idx: usize = (h / 2) as usize;
        const field: i32 = h % 2;
        var ins: Inst = out.get(idx);
        if field == 0 { ins.a = target; } else { ins.b = target; }
        out.set(idx, ins);
        i = i + 1;
    }
    holes.truncate(0);
}

fn set_field(out: ^vec.Vec(Inst), idx: i32, field: i32, val: i32) -> void {
    var ins: Inst = out.get(idx as usize);
    if field == 0 { ins.a = val; } else { ins.b = val; }
    out.set(idx as usize, ins);
}

fn comp_optional(sub: i32, greedy: bool, nodes: ref(vec.Vec(Node)), out: ^vec.Vec(Inst), holes: ^vec.Vec(i32), cls: ref(vec.Vec(u8))) -> void {
    const sp = emit(out, OP_SPLIT, 0, 0);
    comp_node(sub, nodes, out, holes, cls);
    const end: i32 = out.len() as i32;
    patch_holes(out, holes, end);
    if greedy {
        set_field(out, sp, 0, sp + 1);
        set_field(out, sp, 1, end);
        holes.push(sp * 2 + 1);
    } else {
        set_field(out, sp, 0, end);
        set_field(out, sp, 1, sp + 1);
        holes.push(sp * 2 + 0);
    }
}

fn comp_node(nidx: i32, nodes: ref(vec.Vec(Node)), out: ^vec.Vec(Inst), holes: ^vec.Vec(i32), cls: ref(vec.Vec(u8))) -> void {
    const n: Node = nodes.get(nidx as usize);
    if n.kind == K_EMPTY { return; }
    if n.kind == K_CHAR {
        const _ = emit(out, OP_CHAR, n.a, 0);
        return;
    }
    if n.kind == K_ANY { const _ = emit(out, OP_ANY, 0, 0); return; }
    if n.kind == K_ANY_ALL { const _ = emit(out, OP_ANY_ALL, 0, 0); return; }
    if n.kind == K_CLASS { const _ = emit(out, OP_CLASS, n.a, 0); return; }
    if n.kind == K_BOL { const _ = emit(out, OP_BOL, 0, 0); return; }
    if n.kind == K_EOL { const _ = emit(out, OP_EOL, 0, 0); return; }
    if n.kind == K_BOT { const _ = emit(out, OP_BOT, 0, 0); return; }
    if n.kind == K_EOT { const _ = emit(out, OP_EOT, 0, 0); return; }
    if n.kind == K_WB { const _ = emit(out, OP_WB, 0, 0); return; }
    if n.kind == K_NWB { const _ = emit(out, OP_NWB, 0, 0); return; }
    if n.kind == K_CAT {
        comp_node(n.a, nodes, out, holes, cls);
        patch_holes(out, holes, out.len() as i32);
        comp_node(n.b, nodes, out, holes, cls);
        return;
    }
    if n.kind == K_ALT {
        const sp = emit(out, OP_SPLIT, 0, 0);
        comp_node(n.a, nodes, out, holes, cls);
        const j = emit(out, OP_JMP, 0, 0);
        patch_holes(out, holes, j);
        const rstart: i32 = out.len() as i32;
        comp_node(n.b, nodes, out, holes, cls);
        const end: i32 = out.len() as i32;
        set_field(out, sp, 0, sp + 1);
        set_field(out, sp, 1, rstart);
        set_field(out, j, 0, end);
        return;
    }
    if n.kind == K_GROUP {
        const sslot: i32 = n.b * 2;
        const eslot: i32 = n.b * 2 + 1;
        const _ = emit(out, OP_SAVE, sslot, 0);
        comp_node(n.a, nodes, out, holes, cls);
        patch_holes(out, holes, out.len() as i32);
        const _2 = emit(out, OP_SAVE, eslot, 0);
        return;
    }
    if n.kind == K_STAR {
        const sp = emit(out, OP_SPLIT, 0, 0);
        comp_node(n.a, nodes, out, holes, cls);
        patch_holes(out, holes, sp);
        const _ = emit(out, OP_JMP, sp, 0);
        const end: i32 = out.len() as i32;
        if n.greedy {
            set_field(out, sp, 0, sp + 1);
            set_field(out, sp, 1, end);
            holes.push(sp * 2 + 1);
        } else {
            set_field(out, sp, 0, end);
            set_field(out, sp, 1, sp + 1);
            holes.push(sp * 2 + 0);
        }
        return;
    }
    if n.kind == K_PLUS {
        const body: i32 = out.len() as i32;
        comp_node(n.a, nodes, out, holes, cls);
        const sp = emit(out, OP_SPLIT, 0, 0);
        patch_holes(out, holes, sp);
        if n.greedy {
            set_field(out, sp, 0, body);
            set_field(out, sp, 1, 0);
            holes.push(sp * 2 + 1);
        } else {
            set_field(out, sp, 0, 0);
            set_field(out, sp, 1, body);
            holes.push(sp * 2 + 0);
        }
        return;
    }
    if n.kind == K_QUEST {
        comp_optional(n.a, n.greedy, nodes, out, holes, cls);
        return;
    }
    if n.kind == K_REPEAT {
        const lo: i32 = n.b;
        const hi: i32 = n.c;
        var i: i32 = 0;
        while i < lo {
            if i > 0 { patch_holes(out, holes, out.len() as i32); }
            comp_node(n.a, nodes, out, holes, cls);
            i = i + 1;
        }
        if hi < 0 {
            // (sub)* after the required copies
            patch_holes(out, holes, out.len() as i32);
            const sp = emit(out, OP_SPLIT, 0, 0);
            comp_node(n.a, nodes, out, holes, cls);
            patch_holes(out, holes, sp);
            const _ = emit(out, OP_JMP, sp, 0);
            const end: i32 = out.len() as i32;
            if n.greedy {
                set_field(out, sp, 0, sp + 1);
                set_field(out, sp, 1, end);
                holes.push(sp * 2 + 1);
            } else {
                set_field(out, sp, 0, end);
                set_field(out, sp, 1, sp + 1);
                holes.push(sp * 2 + 0);
            }
        } else {
            var k: i32 = lo;
            while k < hi {
                patch_holes(out, holes, out.len() as i32);
                comp_optional(n.a, n.greedy, nodes, out, holes, cls);
                k = k + 1;
            }
        }
        return;
    }
}

// ---- public compile API ----

pub fn compile(pat: str, ic: bool, dotall: bool) -> Result(Regex, text.String) {
    var st = p_new(pat, ic, dotall);
    const root = p_alt(^st);
    if st.err {
        const em = replace(^st.emsg, text.String.new());
        return Err(em);
    }
    var prog: vec.Vec(Inst) = vec.Vec.new();
    var holes: vec.Vec(i32) = vec.Vec.new();
    comp_node(root, &st.nodes, ^prog, ^holes, &st.cls);
    const plen: i32 = prog.len() as i32;
    patch_holes(^prog, ^holes, plen);
    const _ = emit(^prog, OP_MATCH, 0, 0);
    const clsv = replace(^st.cls, vec.Vec.new());
    const namesv = replace(^st.names, vec.Vec.new());
    return Ok(Regex {
        prog: prog,
        cls: clsv,
        ngroups: st.ngroups,
        ic: st.ic,
        dotall: dotall,
        names: namesv,
    });
}

pub fn Regex.empty() -> Regex {
    return Regex {
        prog: vec.Vec.new(),
        cls: vec.Vec.new(),
        ngroups: 0,
        ic: false,
        dotall: false,
        names: vec.Vec.new(),
    };
}

pub fn Regex.group_index(self: &Regex, name: str) -> i32 {
    var i: usize = 0;
    while i < self.names.len() {
        const nm: ref(text.String) = self.names.get_ref(i);
        if u.bytes_eq(nm.as_str(), name) { return i as i32 + 1; }
        i = i + 1;
    }
    return -1;
}

// ---- matcher ----

fn class_match(self: &Regex, off: i32, c: u8) -> bool {
    const o: usize = off as usize;
    const neg: bool = self.cls.get(o) != 0;
    const n: usize = (self.cls.get(o + 1) as usize)
                   + (self.cls.get(o + 2) as usize) * 256
                   + (self.cls.get(o + 3) as usize) * (65536 as usize)
                   + (self.cls.get(o + 4) as usize) * (16777216 as usize);
    var matched: bool = false;
    var r: usize = 0;
    while r < n {
        const lo = self.cls.get(o + 5 + r * 2);
        const hi = self.cls.get(o + 6 + r * 2);
        if c >= lo && c <= hi { matched = true; break; }
        if self.ic {
            const lc = u.to_lower(c);
            const uc = u.to_upper(c);
            if (lc >= lo && lc <= hi) || (uc >= lo && uc <= hi) { matched = true; break; }
        }
        r = r + 1;
    }
    return matched != neg;
}

fn char_eq(self: &Regex, a: u8, b: u8) -> bool {
    if a == b { return true; }
    if self.ic { return u.eq_ci(a, b); }
    return false;
}

fn utf8_step(text: str, pos: usize) -> usize {
    const c = text[pos];
    if c < 128 { return 1; }
    if c >= 194 && c <= 223 && pos + 1 < text.len { return 2; }
    if c >= 224 && c <= 239 && pos + 2 < text.len { return 3; }
    if c >= 240 && c <= 244 && pos + 3 < text.len { return 4; }
    return 1;
}

fn word_at(text: str, pos: usize) -> bool {
    if pos >= text.len { return false; }
    return u.is_word(text[pos]);
}

fn at_boundary(text: str, pos: usize) -> bool {
    var before: bool = false;
    var after: bool = false;
    if pos > 0 { before = u.is_word(text[pos - 1]); }
    if pos < text.len { after = u.is_word(text[pos]); }
    return before != after;
}

struct Frame {
    pc: i32,
    pos: usize,
    undo: usize,
}

struct Undo {
    slot: usize,
    old: i64,
}

fn vm_backtrack(stack: ^vec.Vec(Frame), undo: ^vec.Vec(Undo), caps: ^vec.Vec(i64),
                out_pc: ^i32, out_pos: ^usize) -> bool {
    while stack.len() > 0 {
        var fr_ok: bool = false;
        var fpc: i32 = 0;
        var fpos: usize = 0;
        var fundo: usize = 0;
        match stack.pop() {
            Some(fr) => { fpc = fr.pc; fpos = fr.pos; fundo = fr.undo; fr_ok = true; }
            None => { }
        }
        if fr_ok {
            while undo.len() > fundo {
                match undo.pop() {
                    Some(un) => { caps.set(un.slot, un.old); }
                    None => { }
                }
            }
            *out_pc = fpc;
            *out_pos = fpos;
            return true;
        }
    }
    return false;
}

fn vm_run(re: &Regex, text: str, pos0: usize, pc0: i32, caps: ^vec.Vec(i64), steps: ^i32) -> i64 {
    var stack: vec.Vec(Frame) = vec.Vec.new();
    var undo: vec.Vec(Undo) = vec.Vec.new();
    var p: usize = pc0 as usize;
    var pos: usize = pos0;
    while true {
        if *steps <= 0 { return -1; }
        *steps = *steps - 1;
        if p >= re.prog.len() {
            var npc: i32 = 0;
            var npos: usize = 0;
            if !vm_backtrack(^stack, ^undo, caps, ^npc, ^npos) { return -1; }
            p = npc as usize;
            pos = npos;
            continue;
        }
        const ins: Inst = re.prog.get(p);
        if ins.op == OP_MATCH { return pos as i64; }
        if ins.op == OP_JMP {
            p = ins.a as usize;
            continue;
        }
        if ins.op == OP_SPLIT {
            stack.push(Frame { pc: ins.b, pos: pos, undo: undo.len() });
            p = ins.a as usize;
            continue;
        }
        if ins.op == OP_SAVE {
            const slot: usize = ins.a as usize;
            if slot >= caps.len() { return -1; }
            undo.push(Undo { slot: slot, old: caps.get(slot) });
            caps.set(slot, pos as i64);
            p = p + 1;
            continue;
        }
        var ok: bool = false;
        if ins.op == OP_CHAR {
            if pos < text.len && char_eq(re, text[pos], ins.a as u8) {
                pos = pos + 1;
                ok = true;
            }
        } else if ins.op == OP_ANY {
            if pos < text.len && (re.dotall || text[pos] != 10) {
                pos = pos + utf8_step(text, pos);
                ok = true;
            }
        } else if ins.op == OP_ANY_ALL {
            if pos < text.len {
                pos = pos + utf8_step(text, pos);
                ok = true;
            }
        } else if ins.op == OP_CLASS {
            if pos < text.len && class_match(re, ins.a, text[pos]) {
                pos = pos + 1;
                ok = true;
            }
        } else if ins.op == OP_BOL {
            if pos == 0 || text[pos - 1] == 10 { ok = true; }
        } else if ins.op == OP_EOL {
            if pos == text.len || text[pos] == 10 { ok = true; }
        } else if ins.op == OP_BOT {
            if pos == 0 { ok = true; }
        } else if ins.op == OP_EOT {
            if pos == text.len { ok = true; }
        } else if ins.op == OP_WB {
            if at_boundary(text, pos) { ok = true; }
        } else if ins.op == OP_NWB {
            if !at_boundary(text, pos) { ok = true; }
        }
        if ok {
            p = p + 1;
        } else {
            var npc2: i32 = 0;
            var npos2: usize = 0;
            if !vm_backtrack(^stack, ^undo, caps, ^npc2, ^npos2) { return -1; }
            p = npc2 as usize;
            pos = npos2;
        }
    }
}

pub fn Regex.nslots(self: &Regex) -> usize {
    return (self.ngroups as usize + 1) * 2;
}

// Find the leftmost-first match starting at or after `from`.  `caps` is
// resized to nslots() and filled with byte offsets (-1 for unset groups).
pub fn Regex.find_from(self: &Regex, text: str, from: usize, caps: ^vec.Vec(i64)) -> Span {
    const ns = Regex.nslots(self);
    caps.truncate(0);
    var z: usize = 0;
    while z < ns {
        caps.push(-1);
        z = z + 1;
    }
    var at: usize = from;
    while at <= text.len {
        var k: usize = 0;
        while k < ns {
            caps.set(k, -1);
            k = k + 1;
        }
        caps.set(0, at as i64);
        var steps: i32 = 20000000;
        const e = vm_run(self, text, at, 0, caps, ^steps);
        if e >= 0 {
            caps.set(1, e);
            return Span { found: true, s: at, e: e as usize };
        }
        at = at + 1;
    }
    return Span { found: false, s: 0, e: 0 };
}

pub fn Regex.find(self: &Regex, text: str, caps: ^vec.Vec(i64)) -> Span {
    return self.find_from(text, 0, caps);
}

pub fn Regex.is_match(self: &Regex, text: str) -> bool {
    var caps: vec.Vec(i64) = vec.Vec.new();
    const sp = self.find(text, ^caps);
    return sp.found;
}
