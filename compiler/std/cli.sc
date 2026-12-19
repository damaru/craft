// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/cli.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - Cmd.parse loop termination: decreases(args.len - i) — every branch
//     strictly advances `i` by at least 1.
//   - Purity split: Cmd.parse is pure (no OS calls, freestanding-compatible);
//     Cmd.parse_or_exit is binding-backed (calls os.args, io.stderr, os.exit).
// ============================================================================

use text = include(std/str.sc);
use vec = include(std/vec.sc);
use map = include(std/map.sc);
use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use os = include(std/os.sc);
use io = include(std/io.sc);
use error = include(std/error.sc);

pub enum CliErrKind {
    UnknownFlag,
    MissingValue,
    UnexpectedArg,
    MissingRequired,
    HelpRequested,
}

pub struct CliErr {
    pub kind: CliErrKind,
    pub detail: text.String,
}

pub fn CliErr.message(self: &CliErr) -> str(static) {
    match self.kind {
        CliErrKind.UnknownFlag     => { return "unknown flag"; }
        CliErrKind.MissingValue    => { return "missing option value"; }
        CliErrKind.UnexpectedArg   => { return "unexpected positional argument"; }
        CliErrKind.MissingRequired => { return "missing required option"; }
        CliErrKind.HelpRequested   => { return "help requested"; }
    }
}

satisfy error.Error(CliErr) {
    const message = CliErr.message;
}

pub struct FlagDef {
    pub name: text.String,
    pub short: u8,
    pub help: text.String,
}

pub struct OptDef {
    pub name: text.String,
    pub short: u8,
    pub required: bool,
    pub help: text.String,
}

pub struct Matches {
    flags: map.Map(text.String, bool),
    opts: map.Map(text.String, text.String),
    pos: vec.Vec(text.String),
}

pub fn Matches.has_flag(self: &Matches, name: str) -> bool {
    const k: text.String = text.String.from_str(name);
    match self.flags.get(&k) {
        Some(v) => { return *v; }
        None => { return false; }
    }
}

pub fn Matches.get_opt(a: lifetime, self: ref(a, Matches), name: str) -> Option(str(a)) {
    const k: text.String = text.String.from_str(name);
    match self.opts.get(&k) {
        Some(v) => { return Some(v.as_str()); }
        None => { return None; }
    }
}

pub fn Matches.positional_len(self: &Matches) -> usize {
    return self.pos.len();
}

pub fn Matches.positional(a: lifetime, self: ref(a, Matches), i: usize) -> Option(str(a)) {
    if i >= self.pos.len() { return None; }
    const s: ref(a, text.String) = self.pos.get_ref(i);
    return Some(s.as_str());
}

pub struct Cmd {
    pub name: text.String,
    pub about: text.String,
    flags: vec.Vec(FlagDef),
    opts: vec.Vec(OptDef),
}

pub fn Cmd.new(name: str, about: str) -> Cmd {
    return Cmd {
        name: text.String.from_str(name),
        about: text.String.from_str(about),
        flags: vec.Vec.new(),
        opts: vec.Vec.new(),
    };
}

pub fn Cmd.flag(self: ^Cmd, name: str, short: u8, help: str) -> void {
    self.flags.push(FlagDef {
        name: text.String.from_str(name),
        short: short,
        help: text.String.from_str(help),
    });
}

pub fn Cmd.opt(self: ^Cmd, name: str, short: u8, required: bool, help: str) -> void {
    self.opts.push(OptDef {
        name: text.String.from_str(name),
        short: short,
        required: required,
        help: text.String.from_str(help),
    });
}

fn str_eq(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}

fn find_flag(self: &Cmd, name: str) -> bool {
    const n: usize = self.flags.len();
    var i: usize = 0;
    while i < n {
        if str_eq(self.flags.get_ref(i).name.as_str(), name) { return true; }
        i = i + 1;
    }
    return false;
}

fn find_opt(self: &Cmd, name: str) -> bool {
    const n: usize = self.opts.len();
    var i: usize = 0;
    while i < n {
        if str_eq(self.opts.get_ref(i).name.as_str(), name) { return true; }
        i = i + 1;
    }
    return false;
}

// TODO(M7-RULES): decreases(args.len - i) on main parse loop.
pub fn Cmd.parse(self: &Cmd, args: []str) -> Result(Matches, CliErr) {
    var m: Matches = Matches {
        flags: map.Map.new(),
        opts: map.Map.new(),
        pos: vec.Vec.new(),
    };
    var i: usize = 0;
    var rest_pos: bool = false;
    while i < args.len {
        const a: str = args[i];
        if !rest_pos && str_eq(a, "--") {
            rest_pos = true;
            i = i + 1;
        } else if !rest_pos && (str_eq(a, "--help") || str_eq(a, "-h")) {
            return Err(CliErr { kind: CliErrKind.HelpRequested, detail: text.String.from_str(a) });
        } else if !rest_pos && a.len > 2 && a[0] == 45 && a[1] == 45 {
            const key: str = a[2..a.len];
            if find_flag(self, key) {
                const _ = m.flags.insert(text.String.from_str(key), true);
                i = i + 1;
            } else if find_opt(self, key) {
                if i + 1 >= args.len {
                    return Err(CliErr { kind: CliErrKind.MissingValue, detail: text.String.from_str(key) });
                }
                const _ = m.opts.insert(text.String.from_str(key), text.String.from_str(args[i + 1]));
                i = i + 2;
            } else {
                return Err(CliErr { kind: CliErrKind.UnknownFlag, detail: text.String.from_str(key) });
            }
        } else {
            m.pos.push(text.String.from_str(a));
            i = i + 1;
        }
    }
    const on: usize = self.opts.len();
    var j: usize = 0;
    while j < on {
        const od: &OptDef = self.opts.get_ref(j);
        if od.required {
            const k: text.String = text.String.from_str(od.name.as_str());
            if !m.opts.contains_key(&k) {
                return Err(CliErr {
                    kind: CliErrKind.MissingRequired,
                    detail: text.String.from_str(od.name.as_str()),
                });
            }
        }
        j = j + 1;
    }
    return Ok(m);
}

pub fn Cmd.write_help(a: lifetime, self: &Cmd, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    match f.write_str(self.name.as_str()) { Err(e) => { return Err(e); } Ok(_) => { } }
    match f.write_str(" - ") { Err(e) => { return Err(e); } Ok(_) => { } }
    match f.write_str(self.about.as_str()) { Err(e) => { return Err(e); } Ok(_) => { } }
    return f.write_str("\n");
}

// Binding-backed convenience entrypoint.
pub fn Cmd.parse_or_exit(self: &Cmd) -> Matches {
    const raw: vec.Vec(str(static)) = os.args().to_vec();
    var args_arr: [64]str(static);
    var count: usize = 0;
    var i: usize = 1;
    while i < raw.len() && count < 64 {
        args_arr[count] = *raw.get_ref(i);
        count = count + 1;
        i = i + 1;
    }
    match self.parse(args_arr[0..count]) {
        Ok(m) => { return m; }
        Err(e) => {
            var err_out: io.Stderr = io.stderr();
            const _ = rw.write_str(^err_out, e.message());
            const _ = rw.write_str(^err_out, "\n");
            match e.kind {
                CliErrKind.HelpRequested => { os.exit(0); }
                _ => { os.exit(2); }
            }
        }
    }
}
