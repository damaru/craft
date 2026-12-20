// ignore.sc — .gitignore / .ignore / .rgignore support (port of ripgrep's
// ignore crate).  A rule stack is owned by the walker (no global mutable state).
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use io = include(std/io.sc);
use fs = include(std/fs.sc);
use glob = include("glob.sc");
use u = include("util.sc");

pub struct Rule {
    pub pat: text.String,
    pub neg: bool,
    pub dir_only: bool,
    pub anchored: bool,
    pub has_slash: bool,
    pub base: text.String,
    pub prefix: text.String,
    pub kind: u8,
    pub epoch: i32,
}

pub struct Ignore {
    pub rules: vec.Vec(Rule),
    pub marks: vec.Vec(usize),
    pub git_epoch: i32,
    pub epoch_stack: vec.Vec(i32),
}

pub fn Ignore.new() -> Ignore {
    return Ignore { rules: vec.Vec.new(), marks: vec.Vec.new(), git_epoch: 0, epoch_stack: vec.Vec.new() };
}

fn add_rule(self: ^Ignore, line0: str, base: str, prefix: str, kind: u8) -> void {
    var line: str = line0;
    // strip trailing CR/whitespace (unescaped spaces are ignored at EOL)
    var end: usize = line.len;
    while end > 0 {
        const c = line[end - 1];
        if c == 13 || c == 32 || c == 9 {
            if c == 32 && end >= 2 && line[end - 2] == 92 { break; }
            end = end - 1;
        } else { break; }
    }
    line = line[0..end];
    if line.len == 0 { return; }
    if line[0] == 35 { return; } // comment
    var neg: bool = false;
    if line.len > 0 && line[0] == 33 {
        neg = true;
        line = line[1..line.len];
    } else if line.len > 1 && line[0] == 92 && line[1] == 35 {
        line = line[1..line.len];
    } else if line.len > 1 && line[0] == 92 && line[1] == 33 {
        line = line[1..line.len];
    }
    if line.len == 0 { return; }
    var dir_only: bool = false;
    if line[line.len - 1] == 47 {
        dir_only = true;
        line = line[0..line.len - 1];
    }
    if line.len == 0 { return; }
    var anchored: bool = false;
    if line[0] == 47 {
        anchored = true;
        line = line[1..line.len];
    }
    var has_slash: bool = false;
    var i: usize = 0;
    while i < line.len {
        if line[i] == 92 { i = i + 2; continue; }
        if line[i] == 47 { has_slash = true; break; }
        i = i + 1;
    }
    if has_slash { anchored = true; }
    self.rules.push(Rule {
        pat: text.String.from_str(line),
        neg: neg,
        dir_only: dir_only,
        anchored: anchored,
        has_slash: has_slash,
        base: text.String.from_str(base),
        prefix: text.String.from_str(prefix),
        kind: kind,
        epoch: self.git_epoch,
    });
}

pub fn Ignore.add_file(self: ^Ignore, path: str, base: str) -> void {
    self.add_file_kind(path, base, "", 3);
}

pub fn Ignore.add_file_in(self: ^Ignore, path: str, base: str, prefix: str) -> void {
    self.add_file_kind(path, base, prefix, 4);
}

pub fn Ignore.add_file_kind(self: ^Ignore, path: str, base: str, prefix: str, kind: u8) -> void {
    match io.read_file(path) {
        Err(_) => { return; }
        Ok(content0) => {
            var content: text.String = content0;
            const s: str = content.as_str();
            var i: usize = 0;
            while i < s.len {
                var ls: usize = i;
                while i < s.len && s[i] != 10 { i = i + 1; }
                const le: usize = i;
                if i < s.len { i = i + 1; }
                if le > ls {
                    add_rule(self, s[ls..le], base, prefix, kind);
                }
            }
        }
    }
}

// Load the ignore files found in directory `actual_dir`, applying rules
// relative to `rel_dir` (the directory's path relative to the search root).
pub fn Ignore.push_dir(self: ^Ignore, actual_dir: str, rel_dir: str, no_ignore: bool, no_ignore_vcs: bool) -> void {
    self.marks.push(self.rules.len());
    self.epoch_stack.push(self.git_epoch);
    if !no_ignore && fs_exists(actual_dir) {
        self.git_epoch = self.git_epoch + 1;
    }
    if no_ignore { return; }
    if !no_ignore_vcs {
        const p1 = u.join_path(actual_dir, ".gitignore");
        self.add_file_kind(p1.as_str(), rel_dir, "", 0);
        const p2 = u.join_path(actual_dir, ".git/info/exclude");
        self.add_file_kind(p2.as_str(), rel_dir, "", 0);
    }
    const p3 = u.join_path(actual_dir, ".ignore");
    self.add_file_kind(p3.as_str(), rel_dir, "", 1);
    const p4 = u.join_path(actual_dir, ".rgignore");
    self.add_file_kind(p4.as_str(), rel_dir, "", 2);
}

pub fn Ignore.pop_dir(self: ^Ignore) -> void {
    if self.marks.len() == 0 { return; }
    var mark: usize = 0;
    match self.marks.pop() {
        Some(v) => { mark = v; }
        None => { return; }
    }
    match self.epoch_stack.pop() {
        Some(e) => { self.git_epoch = e; }
        None => { }
    }
    self.rules.truncate(mark);
}

fn rule_matches(rule: ref(Rule), rel_path: str, is_dir: bool) -> bool {
    var rel: str = rel_path;
    const b: str = rule.base.as_str();
    if b.len > 0 {
        if rel.len <= b.len { return false; }
        if !u.starts_with_at(rel, b, 0, false) { return false; }
        if rel[b.len] != 47 { return false; }
        rel = rel[b.len + 1..rel.len];
    }
    if rule.prefix.len() > 0 && (rule.anchored || rule.has_slash) {
        const pref: str = rule.prefix.as_str();
        var eff: text.String = u.join_path(pref, rel);
        return glob.pattern_matches_item(
            rule.pat.as_str(), eff.as_str(), false,
            rule.dir_only, rule.anchored, rule.has_slash, is_dir);
    }
    return glob.pattern_matches_item(
        rule.pat.as_str(), rel, false,
        rule.dir_only, rule.anchored, rule.has_slash, is_dir);
}

pub fn Ignore.mark(self: &Ignore) -> usize {
    return self.rules.len();
}

pub fn Ignore.truncate(self: ^Ignore, mark: usize) -> void {
    self.rules.truncate(mark);
}

fn fs_exists(dir: str) -> bool {
    return fs.exists(u.join_path(dir, ".git").as_str());
}

pub fn Ignore.is_ignored(self: &Ignore, rel_path: str, is_dir: bool) -> bool {
    var ignored: bool = false;
    var i: usize = 0;
    while i < self.rules.len() {
        const r: ref(Rule) = self.rules.get_ref(i);
        if r.kind == 0 && r.epoch != self.git_epoch { i = i + 1; continue; }
        if rule_matches(r, rel_path, is_dir) {
            ignored = !r.neg;
        }
        i = i + 1;
    }
    return ignored;
}
