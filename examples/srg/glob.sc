// glob.sc — globset-compatible wildcard matching for srg.
//
// Supports *, **, ?, [...], [!...], {a,b}, backslash escapes and optional
// case-insensitivity.  Patterns are matched against a path relative to the
// search root (leading "./" is ignored), basename-style when the pattern has
// no '/', and path-style otherwise (matching globset/gitignore behavior).
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use u = include("util.sc");

pub struct GPat {
    pub pat: text.String,
    pub neg: bool,
    pub ic: bool,
    pub dir_only: bool,
    pub anchored: bool,
    pub has_slash: bool,
}

pub struct GlobSet {
    pub items: vec.Vec(GPat),
    pub nincl: usize,
}

pub fn GlobSet.new() -> GlobSet {
    return GlobSet { items: vec.Vec.new(), nincl: 0 };
}

// ---- brace expansion ----

fn append_range(out: ^text.String, s: str, from: usize, to: usize) -> void {
    var i: usize = from;
    while i < to {
        out.push_byte(s[i]);
        i = i + 1;
    }
}

fn expand_braces_into(raw: str, out: ^vec.Vec(text.String), depth: i32) -> void {
    if depth > 8 { out.push(text.String.from_str(raw)); return; }
    var open: usize = raw.len;
    var i: usize = 0;
    while i < raw.len {
        if raw[i] == 92 { i = i + 2; continue; }
        if raw[i] == 123 { open = i; break; }
        i = i + 1;
    }
    if open >= raw.len { out.push(text.String.from_str(raw)); return; }
    var close: usize = raw.len;
    var level: i32 = 0;
    i = open;
    var comma: usize = raw.len;
    var ncomma: usize = 0;
    while i < raw.len {
        const c = raw[i];
        if c == 92 { i = i + 2; continue; }
        if c == 123 { level = level + 1; }
        else if c == 125 {
            level = level - 1;
            if level == 0 { close = i; break; }
        } else if c == 44 && level == 1 {
            ncomma = ncomma + 1;
            if comma >= raw.len { comma = i; }
        }
        i = i + 1;
    }
    if close >= raw.len || ncomma == 0 {
        out.push(text.String.from_str(raw));
        return;
    }
    // split alternatives at top-level commas between open+1..close
    var alt_start: usize = open + 1;
    i = open + 1;
    level = 0;
    while i <= close {
        const at_end: bool = i == close;
        var is_sep: bool = at_end;
        if !at_end {
            const c = raw[i];
            if c == 92 { i = i + 2; continue; }
            if c == 123 { level = level + 1; }
            else if c == 125 { level = level - 1; }
            else if c == 44 && level == 0 { is_sep = true; }
        }
        if is_sep {
            var part: text.String = text.String.new();
            append_range(^part, raw, 0, open);
            append_range(^part, raw, alt_start, i);
            append_range(^part, raw, close + 1, raw.len);
            expand_braces_into(part.as_str(), out, depth + 1);
            alt_start = i + 1;
        }
        if at_end { break; }
        i = i + 1;
    }
}

// ---- byte matcher ----

fn class_match_at(pat: str, pi: usize, c: u8, ic: bool, out_next: ^usize) -> bool {
    // pat[pi] == '['. Returns matched; writes next index after class.
    var j: usize = pi + 1;
    var neg: bool = false;
    if j < pat.len && (pat[j] == 33 || pat[j] == 94) {
        neg = true;
        j = j + 1;
    }
    var matched: bool = false;
    var first: bool = true;
    while j < pat.len {
        if pat[j] == 93 && !first { break; }
        first = false;
        var lo: u8 = pat[j];
        if lo == 92 && j + 1 < pat.len {
            j = j + 1;
            lo = pat[j];
        }
        j = j + 1;
        var hi: u8 = lo;
        if j + 1 < pat.len && pat[j] == 45 && pat[j + 1] != 93 {
            j = j + 1;
            hi = pat[j];
            if hi == 92 && j + 1 < pat.len {
                j = j + 1;
                hi = pat[j];
            }
            j = j + 1;
        }
        if c >= lo && c <= hi { matched = true; }
        if ic {
            const lc = u.to_lower(c);
            const uc = u.to_upper(c);
            if (lc >= lo && lc <= hi) || (uc >= lo && uc <= hi) { matched = true; }
        }
    }
    if j < pat.len && pat[j] == 93 { j = j + 1; }
    *out_next = j;
    return matched != neg;
}

fn gm_rec(pat: str, pi: usize, s: str, si: usize, ic: bool, depth: i32) -> bool {
    if depth > 4096 { return false; }
    var p: usize = pi;
    var t: usize = si;
    while p < pat.len {
        const pc = pat[p];
        if pc == 42 { // '*'
            var stars: usize = 0;
            var j: usize = p;
            while j < pat.len && pat[j] == 42 { stars = stars + 1; j = j + 1; }
            if stars >= 2 {
                // '**/' can match zero directory levels.
                if j < pat.len && pat[j] == 47 {
                    if gm_rec(pat, j + 1, s, t, ic, depth + 1) { return true; }
                    var k: usize = t;
                    while k < s.len {
                        if s[k] == 47 {
                            if gm_rec(pat, j + 1, s, k + 1, ic, depth + 1) { return true; }
                        }
                        k = k + 1;
                    }
                    return false;
                }
                // plain '**' matches anything including '/'
                var k2: usize = t;
                while true {
                    if gm_rec(pat, j, s, k2, ic, depth + 1) { return true; }
                    if k2 >= s.len { break; }
                    k2 = k2 + 1;
                }
                return false;
            }
            // single '*' matches any run of non-'/'
            var k3: usize = t;
            while true {
                if gm_rec(pat, j, s, k3, ic, depth + 1) { return true; }
                if k3 >= s.len { break; }
                if s[k3] == 47 { break; }
                k3 = k3 + 1;
            }
            return false;
        }
        if t >= s.len { return false; }
        const sc = s[t];
        if pc == 63 { // '?'
            if sc == 47 { return false; }
            p = p + 1;
            t = t + 1;
        } else if pc == 91 { // '['
            var nxt: usize = p;
            if !class_match_at(pat, p, sc, ic, ^nxt) { return false; }
            p = nxt;
            t = t + 1;
        } else if pc == 92 && p + 1 < pat.len {
            const lit = pat[p + 1];
            if ic {
                if !u.eq_ci(lit, sc) { return false; }
            } else {
                if lit != sc { return false; }
            }
            p = p + 2;
            t = t + 1;
        } else {
            if ic {
                if !u.eq_ci(pc, sc) { return false; }
            } else {
                if pc != sc { return false; }
            }
            p = p + 1;
            t = t + 1;
        }
    }
    return t >= s.len;
}

pub fn match_glob(pat: str, text0: str, ic: bool) -> bool {
    return gm_rec(pat, 0, text0, 0, ic, 0);
}

// Strip a leading "./" from a path for matching/ignore purposes.
pub fn strip_dot_slash(p: str) -> str {
    if p.len >= 2 && p[0] == 46 && p[1] == 47 { return p[2..p.len]; }
    return p;
}

pub fn pattern_matches_item(pat: str, path: str, ic: bool, dir_only: bool, anchored: bool, has_slash: bool, is_dir: bool) -> bool {
    if dir_only && !is_dir { return false; }
    const path0: str = strip_dot_slash(path);
    var p: str = pat;
    if p.len > 0 && p[0] == 47 {
        p = p[1..p.len];
    }
    if has_slash || anchored {
        return match_glob(p, path0, ic);
    }
    return match_glob(p, u.basename(path0), ic);
}

pub fn GlobSet.add(self: ^GlobSet, raw: str, ic_force: bool) -> void {
    var neg: bool = false;
    var body: str = raw;
    if body.len > 0 && body[0] == 33 {
        neg = true;
        body = body[1..body.len];
    }
    var dir_only: bool = false;
    if body.len > 1 && body[body.len - 1] == 47 {
        dir_only = true;
        body = body[0..body.len - 1];
    }
    var anchored: bool = false;
    var has_slash: bool = false;
    if body.len > 0 && body[0] == 47 {
        anchored = true;
        has_slash = true;
    }
    var i: usize = 0;
    while i < body.len {
        if body[i] == 92 { i = i + 2; continue; }
        if body[i] == 47 { has_slash = true; break; }
        i = i + 1;
    }
    var expanded: vec.Vec(text.String) = vec.Vec.new();
    expand_braces_into(body, ^expanded, 0);
    var k: usize = 0;
    while k < expanded.len() {
        const p0: ref(text.String) = expanded.get_ref(k);
        self.items.push(GPat {
            pat: p0.clone(),
            neg: neg,
            ic: ic_force,
            dir_only: dir_only,
            anchored: anchored,
            has_slash: has_slash,
        });
        if !neg { self.nincl = self.nincl + 1; }
        k = k + 1;
    }
}

// 0 = no match, 1 = include, -1 = exclude.  Later patterns override earlier.
pub fn GlobSet.matches(self: &GlobSet, path: str, is_dir: bool) -> i32 {
    var result: i32 = 0;
    var i: usize = 0;
    while i < self.items.len() {
        const it: ref(GPat) = self.items.get_ref(i);
        if pattern_matches_item(it.pat.as_str(), path, it.ic, it.dir_only, it.anchored, it.has_slash, is_dir) {
            if it.neg { result = -1; } else { result = 1; }
        }
        i = i + 1;
    }
    return result;
}
