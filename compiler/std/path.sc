// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// This file MUST be reviewed, audited (especially Windows drive/UNC edge cases
// and `..` normalization), and runtime-tested once M6 lands.
//
// Spec:         spec/lib/path.md
// Bindings:     none (Tier 2: allocates String/Vec; textual only, no OS calls)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - normalize idempotence:
//     theorem normalize_idempotent(p: str) -> eq(..., normalize(normalize(p)), normalize(p)) by test(sample(128))
//   - dirname / basename / extension: returned slice lengths <= p.len.
// ============================================================================

use text = include(std/str.sc);
use vec = include(std/vec.sc);

pub const SEP: u8 = 47; // '/'

pub fn is_absolute(p: str) -> bool {
    return p.len > 0 && p[0] == SEP;
}

pub fn join(a: str, b: str) -> text.String {
    if b.len == 0 { return text.String.from_str(a); }
    if is_absolute(b) || a.len == 0 { return text.String.from_str(b); }
    var out: text.String = text.String.with_capacity(a.len + 1 + b.len);
    out.push_str(a);
    if a[a.len - 1] != SEP {
        out.push_byte(SEP);
    }
    out.push_str(b);
    return out;
}

pub fn dirname(a: lifetime, p: str(a)) -> str(a) {
    if p.len == 0 { return "."; }
    var end: usize = p.len;
    while end > 1 && p[end - 1] == SEP {
        end = end - 1;
    }
    var i: usize = end;
    while i > 0 {
        i = i - 1;
        if p[i] == SEP {
            if i == 0 { return "/"; }
            return p[0..i];
        }
    }
    return ".";
}

pub fn basename(a: lifetime, p: str(a)) -> str(a) {
    if p.len == 0 { return ""; }
    var end: usize = p.len;
    while end > 1 && p[end - 1] == SEP {
        end = end - 1;
    }
    if end == 1 && p[0] == SEP { return "/"; }
    var i: usize = end;
    while i > 0 {
        i = i - 1;
        if p[i] == SEP {
            return p[i + 1..end];
        }
    }
    return p[0..end];
}

pub fn extension(a: lifetime, p: str(a)) -> Option(str(a)) {
    const base: str(a) = basename(p);
    var i: usize = base.len;
    while i > 0 {
        i = i - 1;
        if base[i] == 46 { // '.'
            if i == 0 { return None; }
            return Some(base[i + 1..base.len]);
        }
    }
    return None;
}

pub fn stem(a: lifetime, p: str(a)) -> str(a) {
    const base: str(a) = basename(p);
    var i: usize = base.len;
    while i > 0 {
        i = i - 1;
        if base[i] == 46 {
            if i == 0 { return base; }
            return base[0..i];
        }
    }
    return base;
}

// TODO(M7-RULES): Revisit in M7:
//   theorem normalize_idempotent(p: str) -> ... by test(sample(128))
pub fn normalize(p: str) -> text.String {
    if p.len == 0 { return text.String.from_str("."); }
    const abs: bool = is_absolute(p);
    var parts: vec.Vec(str) = vec.Vec.new();
    var i: usize = 0;
    while i < p.len {
        while i < p.len && p[i] == SEP { i = i + 1; }
        const begin: usize = i;
        while i < p.len && p[i] != SEP { i = i + 1; }
        if i > begin {
            const seg: str = p[begin..i];
            if text.equal(seg, ".") {
                // skip
            } else if text.equal(seg, "..") {
                if parts.len() > 0 && !text.equal(parts.get(parts.len() - 1), "..") {
                    const _ = parts.pop();
                } else if !abs {
                    parts.push(seg);
                }
            } else {
                parts.push(seg);
            }
        }
    }
    var out: text.String = text.String.new();
    if abs { out.push_byte(SEP); }
    var k: usize = 0;
    while k < parts.len() {
        if k > 0 { out.push_byte(SEP); }
        out.push_str(parts.get(k));
        k = k + 1;
    }
    if out.len() == 0 {
        if abs { return text.String.from_str("/"); }
        return text.String.from_str(".");
    }
    return out;
}

// ---- Typed paths (Path / PathBuf / Components / Component) ----

pub struct Path(a: lifetime) {
    s: str(a),
}

pub struct PathBuf {
    s: text.String,
}

pub enum Component(a: lifetime) {
    Prefix(str(a)),
    RootDir,
    CurDir,
    ParentDir,
    Normal(str(a)),
}

pub struct Components(a: lifetime) {
    rest: str(a),
    front: bool,
}

pub fn Path.new(a: lifetime, s: str(a)) -> Path(a) {
    return Path { s: s };
}

pub fn Path(a: lifetime).as_str(self: Path(a)) -> str(a) {
    return self.s;
}

pub fn Path(a: lifetime).is_empty(self: Path(a)) -> bool {
    return self.s.len == 0;
}

pub fn Path(a: lifetime).is_absolute(self: Path(a)) -> bool {
    return is_absolute(self.s);
}

pub fn Path(a: lifetime).has_root(self: Path(a)) -> bool {
    if self.s.len == 0 { return false; }
    return self.s[0] == SEP;
}

pub fn Path(a: lifetime).components(self: Path(a)) -> Components(a) {
    return Components { rest: self.s, front: true };
}

fn comp_sep(b: u8) -> bool { return b == SEP; }

fn skip_seps(p: str, from: usize) -> usize {
    var i: usize = from;
    while i < p.len && comp_sep(p[i]) { i = i + 1; }
    return i;
}

pub fn Components(a: lifetime).next(self: ^Components(a)) -> Option(Component(a)) {
    var p: str(a) = self.rest;
    if self.front {
        self.front = false;
        if p.len > 0 && comp_sep(p[0]) {
            self.rest = p[1..p.len];
            return Some(Component.RootDir);
        }
        if p.len > 0 && p[0] == 46 {
            if p.len == 1 || comp_sep(p[1]) {
                const st: usize = skip_seps(p, 1);
                self.rest = p[st..p.len];
                return Some(Component.CurDir);
            }
        }
    }
    const st: usize = skip_seps(p, 0);
    if st != 0 { p = p[st..p.len]; self.rest = p; }
    if p.len == 0 { return None; }
    var i: usize = 0;
    while i < p.len && !comp_sep(p[i]) { i = i + 1; }
    const seg: str(a) = p[0..i];
    self.rest = p[i..p.len];
    if seg.len == 1 && seg[0] == 46 { return Some(Component.CurDir); }
    if seg.len == 2 && seg[0] == 46 && seg[1] == 46 { return Some(Component.ParentDir); }
    return Some(Component.Normal(seg));
}

pub fn Path(a: lifetime).to_path_buf(self: Path(a)) -> PathBuf {
    return PathBuf.from_str(self.s);
}

fn find_last_sep(p: str) -> usize {
    var i: usize = p.len;
    while i > 0 {
        i = i - 1;
        if comp_sep(p[i]) { return i; }
    }
    return p.len;
}

pub fn Path(a: lifetime).parent(self: Path(a)) -> Option(Path(a)) {
    var end: usize = self.s.len;
    while end > 0 && comp_sep(self.s[end - 1]) { end = end - 1; }
    if end == 0 { return None; }
    if end == 1 && comp_sep(self.s[0]) { return None; }
    var i: usize = end;
    while i > 0 {
        i = i - 1;
        if comp_sep(self.s[i]) {
            var pe: usize = i;
            while pe > 0 && comp_sep(self.s[pe - 1]) { pe = pe - 1; }
            if pe == 0 { return Some(Path { s: self.s[0..1] }); }
            return Some(Path { s: self.s[0..pe] });
        }
    }
    return Some(Path { s: self.s[0..0] });
}

pub fn Path(a: lifetime).file_name(self: Path(a)) -> Option(str(a)) {
    const b: str(a) = basename(self.s);
    if b.len == 0 { return None; }
    if b.len == 1 && comp_sep(b[0]) { return None; }
    if b.len == 1 && b[0] == 46 { return None; }
    if b.len == 2 && b[0] == 46 && b[1] == 46 { return None; }
    return Some(b);
}

pub fn Path(a: lifetime).extension(self: Path(a)) -> Option(str(a)) {
    match self.file_name() {
        None => { return None; }
        Some(nm) => { return extension(nm); }
    }
}

pub fn Path(a: lifetime).file_stem(self: Path(a)) -> Option(str(a)) {
    match self.file_name() {
        None => { return None; }
        Some(nm) => {
            var i: usize = nm.len;
            while i > 0 {
                i = i - 1;
                if nm[i] == 46 {
                    if i == 0 { return Some(nm); }
                    return Some(nm[0..i]);
                }
            }
            return Some(nm);
        }
    }
}

fn comps_equal(a: str, b: str) -> bool {
    var ca = Path.new(a).components();
    var cb = Path.new(b).components();
    while true {
        match ca.next() {
            None => {
                match cb.next() {
                    None => { return true; }
                    Some(_) => { return false; }
                }
            }
            Some(x) => {
                match cb.next() {
                    None => { return false; }
                    Some(y) => {
                        match x {
                            Component.RootDir => {
                                match y { Component.RootDir => { } default => { return false; } }
                            }
                            Component.CurDir => {
                                match y { Component.CurDir => { } default => { return false; } }
                            }
                            Component.ParentDir => {
                                match y { Component.ParentDir => { } default => { return false; } }
                            }
                            Component.Normal(xs) => {
                                match y {
                                    Component.Normal(ys) => {
                                        if !text.equal(xs, ys) { return false; }
                                    }
                                    default => { return false; }
                                }
                            }
                            Component.Prefix(xs) => {
                                match y {
                                    Component.Prefix(ys) => {
                                        if !text.equal(xs, ys) { return false; }
                                    }
                                    default => { return false; }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

pub fn Path(a: lifetime).starts_with(b: lifetime, self: Path(a), base: Path(b)) -> bool {
    return starts_with_str(self.s, base.as_str());
}

pub fn Path(a: lifetime).ends_with(b: lifetime, self: Path(a), tail: Path(b)) -> bool {
    return ends_with_str(self.s, tail.as_str());
}

fn starts_with_str(p: str, base: str) -> bool {
    var cp = Path.new(base).components();
    var c = Path.new(p).components();
    while true {
        match cp.next() {
            None => { return true; }
            Some(bc) => {
                match c.next() {
                    None => { return false; }
                    Some(pc) => {
                        match bc {
                            Component.RootDir => {
                                match pc { Component.RootDir => { } default => { return false; } }
                            }
                            Component.CurDir => {
                                match pc { Component.CurDir => { } default => { return false; } }
                            }
                            Component.ParentDir => {
                                match pc { Component.ParentDir => { } default => { return false; } }
                            }
                            Component.Normal(bs) => {
                                match pc {
                                    Component.Normal(ps) => { if !text.equal(bs, ps) { return false; } }
                                    default => { return false; }
                                }
                            }
                            Component.Prefix(bs) => {
                                match pc {
                                    Component.Prefix(ps) => { if !text.equal(bs, ps) { return false; } }
                                    default => { return false; }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

fn ends_with_str(p: str, tail: str) -> bool {
    var cp = Path.new(p).components();
    var ct = Path.new(tail).components();
    var plen: usize = 0;
    var tlen: usize = 0;
    var i: usize = 0;
    while true {
        match cp.next() {
            None => { break; }
            Some(_) => { plen = plen + 1; }
        }
    }
    while true {
        match ct.next() {
            None => { break; }
            Some(_) => { tlen = tlen + 1; }
        }
    }
    if tlen > plen { return false; }
    var skip: usize = plen - tlen;
    var c2 = Path.new(p).components();
    var t2 = Path.new(tail).components();
    var j: usize = 0;
    while j < skip {
        match c2.next() { Some(_) => { } None => { return false; } }
        j = j + 1;
    }
    while true {
        match t2.next() {
            None => { return true; }
            Some(tc) => {
                match c2.next() {
                    None => { return false; }
                    Some(pc) => {
                        match tc {
                            Component.RootDir => { match pc { Component.RootDir => { } default => { return false; } } }
                            Component.CurDir => { match pc { Component.CurDir => { } default => { return false; } } }
                            Component.ParentDir => { match pc { Component.ParentDir => { } default => { return false; } } }
                            Component.Normal(ts) => { match pc { Component.Normal(ps) => { if !text.equal(ts, ps) { return false; } } default => { return false; } } }
                            Component.Prefix(ts) => { match pc { Component.Prefix(ps) => { if !text.equal(ts, ps) { return false; } } default => { return false; } } }
                        }
                    }
                }
            }
        }
    }
    return false;
}

pub fn Path(a: lifetime).strip_prefix(b: lifetime, self: Path(a), base: Path(b)) -> Option(Path(a)) {
    if !starts_with_str(self.s, base.as_str()) { return None; }
    var skip: usize = 0;
    var cb = Path.new(base.as_str()).components();
    var c = Path.new(self.s).components();
    // Walk components of base to find byte offset after them.
    const bs: str = base.as_str();
    var i: usize = 0;
    var count: usize = 0;
    while true {
        match cb.next() { None => { break; } Some(_) => { count = count + 1; } }
    }
    var k: usize = 0;
    var in_sep: bool = false;
    while i < self.s.len && k < count {
        if comp_sep(self.s[i]) { in_sep = true; i = i + 1; }
        else {
            if in_sep { k = k + 1; in_sep = false; }
            if k < count {
                while i < self.s.len && !comp_sep(self.s[i]) { i = i + 1; }
            }
        }
    }
    skip = i;
    return Some(Path { s: self.s[skip..self.s.len] });
}

pub fn Path(a: lifetime).join(self: Path(a), other: str) -> PathBuf {
    return PathBuf.from_str(join(self.s, other).as_str());
}

pub fn Path(a: lifetime).with_extension(self: Path(a), ext: str) -> PathBuf {
    var out: PathBuf = PathBuf.from_str(self.s);
    const _ = out.set_extension(ext);
    return out;
}

pub fn Path(a: lifetime).with_file_name(self: Path(a), name: str) -> PathBuf {
    var out: PathBuf = PathBuf.from_str(self.s);
    out.set_file_name(name);
    return out;
}

pub fn Path(a: lifetime).normalize(self: Path(a)) -> PathBuf {
    return PathBuf.from_str(normalize(self.s).as_str());
}

pub fn PathBuf.new() -> PathBuf {
    return PathBuf { s: text.String.new() };
}

pub fn PathBuf.from_str(s: str) -> PathBuf {
    return PathBuf { s: text.String.from_str(s) };
}

pub fn PathBuf.as_str(a: lifetime, self: ref(a, PathBuf)) -> str(a) {
    return self.s.as_str();
}

pub fn PathBuf.as_path(a: lifetime, self: ref(a, PathBuf)) -> Path(a) {
    return Path { s: self.s.as_str() };
}

pub fn PathBuf.push(self: ^PathBuf, p: str) {
    if is_absolute(p) || self.s.len() == 0 {
        self.s.clear();
        self.s.push_str(p);
        return;
    }
    const cur: str = self.s.as_str();
    if cur.len > 0 && cur[cur.len - 1] != SEP { self.s.push_byte(SEP); }
    self.s.push_str(p);
}

pub fn PathBuf.pop(self: ^PathBuf) -> bool {
    const cur: str = self.s.as_str();
    var end: usize = cur.len;
    while end > 0 && comp_sep(cur[end - 1]) { end = end - 1; }
    if end == 0 { return false; }
    if end == 1 && comp_sep(cur[0]) { return false; }
    var i: usize = end;
    while i > 0 {
        i = i - 1;
        if comp_sep(cur[i]) {
            var pe: usize = i;
            while pe > 0 && comp_sep(cur[pe - 1]) { pe = pe - 1; }
            if pe == 0 { self.s.truncate(1); return true; }
            self.s.truncate(pe);
            return true;
        }
    }
    self.s.clear();
    return true;
}

pub fn PathBuf.set_file_name(self: ^PathBuf, name: str) {
    const ok: bool = self.pop();
    if !ok { self.push(name); return; }
    if self.s.len() > 0 {
        const cur: str = self.s.as_str();
        if !comp_sep(cur[cur.len - 1]) {
            self.s.push_byte(SEP);
        }
    }
    self.s.push_str(name);
}

pub fn PathBuf.set_extension(self: ^PathBuf, ext: str) -> bool {
    const cur: str = self.s.as_str();
    var end: usize = cur.len;
    while end > 0 && comp_sep(cur[end - 1]) { end = end - 1; }
    if end == 0 { return false; }
    const trimmed: str = cur[0..end];
    const b: str = basename(trimmed);
    if b.len == 0 || (b.len == 1 && (comp_sep(b[0]) || b[0] == 46)) { return false; }
    if b.len == 2 && b[0] == 46 && b[1] == 46 { return false; }
    var i: usize = b.len;
    while i > 0 {
        i = i - 1;
        if b[i] == 46 {
            if i == 0 { break; }
            const keep: usize = end - b.len + i;
            self.s.truncate(keep);
            if ext.len > 0 { self.s.push_byte(46); self.s.push_str(ext); }
            return true;
        }
    }
    self.s.truncate(end);
    if ext.len > 0 { self.s.push_byte(46); self.s.push_str(ext); }
    return true;
}

pub fn PathBuf.clear(self: ^PathBuf) {
    self.s.clear();
}

pub fn PathBuf.into_string(self: PathBuf) -> text.String {
    return self.s.clone();
}
