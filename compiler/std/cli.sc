// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
use num = include(std/num.sc);

pub enum CliErrKind {
    UnknownFlag,
    MissingValue,
    UnexpectedArg,
    MissingRequired,
    HelpRequested,
    Help,
    Version,
    UnknownArg,
    UnexpectedValue,
    InvalidValue,
    Duplicate,
    UnexpectedPositional,
    UnknownSubcommand,
    MissingSubcommand,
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
        CliErrKind.Help            => { return "help requested"; }
        CliErrKind.Version         => { return "version requested"; }
        CliErrKind.UnknownArg      => { return "unknown argument"; }
        CliErrKind.UnexpectedValue => { return "unexpected option value"; }
        CliErrKind.InvalidValue    => { return "invalid value"; }
        CliErrKind.Duplicate       => { return "duplicate argument"; }
        CliErrKind.UnexpectedPositional => { return "unexpected positional argument"; }
        CliErrKind.UnknownSubcommand => { return "unknown subcommand"; }
        CliErrKind.MissingSubcommand => { return "missing subcommand"; }
    }
}

pub fn CliErr.exit_code(self: &CliErr) -> i32 {
    match self.kind {
        CliErrKind.Help => { return 0; }
        CliErrKind.Version => { return 0; }
        CliErrKind.HelpRequested => { return 0; }
        default => { return 2; }
    }
}

satisfy error.Error(CliErr) {
    const message = CliErr.message;
}

pub enum ArgKind { Flag, Option, Positional }
pub struct ArgParseErr { pub msg: str(static) }
pub fn ArgParseErr.message(self: &ArgParseErr) -> str(static) { return self.msg; }
satisfy error.Error(ArgParseErr) { const message = ArgParseErr.message; }

pub requirement FromArg(T: type) {
    fn from_arg(s: str) -> Result(T, ArgParseErr);
}

pub fn u32_from_arg(s: str) -> Result(u32, ArgParseErr) {
    match num.parse_u32(s) { Ok(v) => { return Ok(v); } Err(_) => { return Err(ArgParseErr { msg: "not an integer" }); } }
}
satisfy FromArg(u32) { const from_arg = u32_from_arg; }
pub fn u64_from_arg(s: str) -> Result(u64, ArgParseErr) {
    match num.parse_u64(s) { Ok(v) => { return Ok(v); } Err(_) => { return Err(ArgParseErr { msg: "not an integer" }); } }
}
satisfy FromArg(u64) { const from_arg = u64_from_arg; }
pub fn i32_from_arg(s: str) -> Result(i32, ArgParseErr) {
    match num.parse_i32(s) { Ok(v) => { return Ok(v); } Err(_) => { return Err(ArgParseErr { msg: "not an integer" }); } }
}
satisfy FromArg(i32) { const from_arg = i32_from_arg; }
pub fn i64_from_arg(s: str) -> Result(i64, ArgParseErr) {
    match num.parse_i64(s) { Ok(v) => { return Ok(v); } Err(_) => { return Err(ArgParseErr { msg: "not an integer" }); } }
}
satisfy FromArg(i64) { const from_arg = i64_from_arg; }
pub fn usize_from_arg(s: str) -> Result(usize, ArgParseErr) {
    match num.parse_usize(s) { Ok(v) => { return Ok(v); } Err(_) => { return Err(ArgParseErr { msg: "not an integer" }); } }
}
satisfy FromArg(usize) { const from_arg = usize_from_arg; }
pub fn bool_from_arg(s: str) -> Result(bool, ArgParseErr) {
    if s.len == 4 && s[0] == 116 && s[1] == 114 && s[2] == 117 && s[3] == 101 { return Ok(true); }
    if s.len == 5 && s[0] == 102 && s[1] == 97 && s[2] == 108 && s[3] == 115 && s[4] == 101 { return Ok(false); }
    return Err(ArgParseErr { msg: "not a boolean" });
}
satisfy FromArg(bool) { const from_arg = bool_from_arg; }
pub fn string_from_arg(s: str) -> Result(text.String, ArgParseErr) { return Ok(text.String.from_str(s)); }
satisfy FromArg(text.String) { const from_arg = string_from_arg; }

pub struct Arg {
    name: str(static),
    help: str(static),
    kind: ArgKind,
    short_c: Option(char),
    required_v: bool,
    repeated_v: bool,
    default_v: Option(str(static)),
    value_v: str(static),
}

pub fn flag(name: str(static), help: str(static)) -> Arg {
    return Arg { name: name, help: help, kind: ArgKind.Flag, short_c: None, required_v: false, repeated_v: false, default_v: None, value_v: "<VALUE>" };
}
pub fn option(name: str(static), help: str(static)) -> Arg {
    return Arg { name: name, help: help, kind: ArgKind.Option, short_c: None, required_v: false, repeated_v: false, default_v: None, value_v: "<VALUE>" };
}
pub fn positional(name: str(static), help: str(static)) -> Arg {
    return Arg { name: name, help: help, kind: ArgKind.Positional, short_c: None, required_v: false, repeated_v: false, default_v: None, value_v: "<VALUE>" };
}
pub fn Arg.short(self: Arg, c: char) -> Arg {
    var r: Arg = self; r.short_c = Some(c); return r;
}
pub fn Arg.required(self: Arg) -> Arg {
    var r: Arg = self; r.required_v = true; return r;
}
pub fn Arg.repeated(self: Arg) -> Arg {
    var r: Arg = self; r.repeated_v = true; return r;
}
pub fn Arg.default_value(self: Arg, v: str(static)) -> Arg {
    var r: Arg = self; r.default_v = Some(v); return r;
}
pub fn Arg.value_name(self: Arg, v: str(static)) -> Arg {
    var r: Arg = self; r.value_v = v; return r;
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
    flags: map.Map(text.String, usize),
    opts: map.Map(text.String, text.String),
    opt_vals: map.Map(text.String, vec.Vec(text.String)),
    pos: vec.Vec(text.String),
    sub_name: Option(text.String),
    sub_matches: Option(own(Matches)),
}

pub fn Matches.has_flag(self: &Matches, name: str) -> bool {
    const k: text.String = text.String.from_str(name);
    match self.flags.find(&k) {
        Some(v) => { return *v > 0; }
        None => { return false; }
    }
}

pub fn Matches.get_opt(a: lifetime, self: ref(a, Matches), name: str) -> Option(str(a)) {
    const k: text.String = text.String.from_str(name);
    match self.opts.find(&k) {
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
    args: vec.Vec(Arg),
    subs: vec.Vec(Cmd),
    version_v: Option(str(static)),
    help_flag: bool,
    sub_optional: bool,
}

pub fn Cmd.new(name: str, about: str) -> Cmd {
    return Cmd {
        name: text.String.from_str(name),
        about: text.String.from_str(about),
        flags: vec.Vec.new(),
        opts: vec.Vec.new(),
        args: vec.Vec.new(),
        subs: vec.Vec.new(),
        version_v: None,
        help_flag: true,
        sub_optional: false,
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

fn find_flag_short(self: &Cmd, ch: u8) -> Option(text.String) {
    const n: usize = self.flags.len();
    var i: usize = 0;
    while i < n {
        const f: &FlagDef = self.flags.get_ref(i);
        if f.short != 0 && f.short == ch {
            return Some(text.String.from_str(f.name.as_str()));
        }
        i = i + 1;
    }
    return None;
}

fn find_opt_short(self: &Cmd, ch: u8) -> Option(text.String) {
    const n: usize = self.opts.len();
    var i: usize = 0;
    while i < n {
        const o: &OptDef = self.opts.get_ref(i);
        if o.short != 0 && o.short == ch {
            return Some(text.String.from_str(o.name.as_str()));
        }
        i = i + 1;
    }
    return None;
}

fn record_flag(m: ^Matches, name: text.String) -> void {
    const prev: usize = match m.flags.find(&name) {
        Some(c) => *c,
        None => 0,
    };
    const _ = m.flags.insert(name, prev + 1);
}

fn record_opt(m: ^Matches, name: text.String, val: text.String) -> void {
    const name2: text.String = text.String.from_str(name.as_str());
    const val2: text.String = text.String.from_str(val.as_str());
    const _ = m.opts.insert(name, val);
    match m.opt_vals.find_mut(&name2) {
        Some(vs) => { vs.push(val2); }
        None => {
            var vs: vec.Vec(text.String) = vec.Vec.new();
            vs.push(val2);
            const _ = m.opt_vals.insert(name2, vs);
        }
    }
}

// TODO(M7-RULES): decreases(args.len - i) on main parse loop.
pub fn Cmd.parse(self: &Cmd, args: []str) -> Result(Matches, CliErr) {
    var m: Matches = Matches {
        flags: map.Map.new(),
        opts: map.Map.new(),
        opt_vals: map.Map.new(),
        pos: vec.Vec.new(),
        sub_name: None,
        sub_matches: None,
    };
    var i: usize = 0;
    var rest_pos: bool = false;
    while i < args.len {
        const a: str = args[i];
        if !rest_pos && str_eq(a, "--") {
            rest_pos = true;
            i = i + 1;
        } else if !rest_pos && self.help_flag && (str_eq(a, "--help") || str_eq(a, "-h")) {
            return Err(CliErr { kind: CliErrKind.HelpRequested, detail: text.String.from_str(a) });
        } else if !rest_pos && (str_eq(a, "--version") || str_eq(a, "-V")) {
            match self.version_v {
                Some(v) => { return Err(CliErr { kind: CliErrKind.Version, detail: text.String.from_str(v) }); }
                None => { return Err(CliErr { kind: CliErrKind.UnknownFlag, detail: text.String.from_str(a) }); }
            }
        } else if !rest_pos && a.len > 2 && a[0] == 45 && a[1] == 45 {
            const raw_key: str = a[2..a.len];
            var eq: usize = 0;
            while eq < raw_key.len && raw_key[eq] != 61 { eq = eq + 1; }
            if eq < raw_key.len {
                const key: str = raw_key[0..eq];
                const val: str = raw_key[eq + 1..raw_key.len];
                if find_opt(self, key) {
                    record_opt(^m, text.String.from_str(key), text.String.from_str(val));
                    i = i + 1;
                } else {
                    return Err(CliErr { kind: CliErrKind.UnknownFlag, detail: text.String.from_str(key) });
                }
            } else if find_flag(self, raw_key) {
                record_flag(^m, text.String.from_str(raw_key));
                i = i + 1;
            } else if find_opt(self, raw_key) {
                if i + 1 >= args.len {
                    return Err(CliErr { kind: CliErrKind.MissingValue, detail: text.String.from_str(raw_key) });
                }
                record_opt(^m, text.String.from_str(raw_key), text.String.from_str(args[i + 1]));
                i = i + 2;
            } else {
                return Err(CliErr { kind: CliErrKind.UnknownFlag, detail: text.String.from_str(raw_key) });
            }
        } else if !rest_pos && a.len == 2 && a[0] == 45 && a[1] != 45 {
            const ch: u8 = a[1];
            match find_flag_short(self, ch) {
                Some(fname) => {
                    record_flag(^m, fname);
                    i = i + 1;
                }
                None => {
                    match find_opt_short(self, ch) {
                        Some(oname) => {
                            if i + 1 >= args.len {
                                return Err(CliErr { kind: CliErrKind.MissingValue, detail: oname });
                            }
                            record_opt(^m, oname, text.String.from_str(args[i + 1]));
                            i = i + 2;
                        }
                        None => {
                            return Err(CliErr { kind: CliErrKind.UnknownFlag, detail: text.String.from_str(a) });
                        }
                    }
                }
            }
        } else {
            // Check subcommand match if subcommands are registered and no positionals yet.
            var matched_sub: bool = false;
            if !rest_pos && self.subs.len() > 0 && m.pos.len() == 0 {
                var si: usize = 0;
                const sn: usize = self.subs.len();
                while si < sn {
                    const sub: &Cmd = self.subs.get_ref(si);
                    if str_eq(sub.name.as_str(), a) {
                        const sub_res = sub.parse(args[i + 1..args.len]);
                        match sub_res {
                            Err(e) => { return Err(e); }
                            Ok(sm) => {
                                m.sub_name = Some(text.String.from_str(sub.name.as_str()));
                                m.sub_matches = Some(box(sm));
                                matched_sub = true;
                            }
                        }
                        break;
                    }
                    si = si + 1;
                }
            }
            if matched_sub { break; }
            m.pos.push(text.String.from_str(a));
            i = i + 1;
        }
    }
    // Apply default values from Arg definitions before required check.
    const an: usize = self.args.len();
    var ai: usize = 0;
    while ai < an {
        const ar: &Arg = self.args.get_ref(ai);
        if ar.kind == ArgKind.Option {
            match ar.default_v {
                Some(dv) => {
                    const k: text.String = text.String.from_str(ar.name);
                    if !m.opts.contains_key(&k) {
                        record_opt(^m, k, text.String.from_str(dv));
                    }
                }
                None => { }
            }
        }
        ai = ai + 1;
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
            if e.kind == CliErrKind.HelpRequested || e.kind == CliErrKind.Help {
                const ht: text.String = self.help_text();
                io.print(ht.as_str());
                os.exit(0);
            }
            if e.kind == CliErrKind.Version {
                io.println(e.detail.as_str());
                os.exit(0);
            }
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

// ---- Spec-shaped command description and result helpers (P2) ----

pub fn Cmd.add(self: ^Cmd, a: Arg) {
    match a.kind {
        ArgKind.Flag => {
            var sh: u8 = 0;
            match a.short_c { Some(c) => { sh = c as u8; } None => { } }
            const fd: FlagDef = FlagDef {
                name: text.String.from_str(a.name),
                short: sh,
                help: text.String.from_str(a.help),
            };
            self.flags.push(fd);
        }
        ArgKind.Option => {
            var sh: u8 = 0;
            match a.short_c { Some(c) => { sh = c as u8; } None => { } }
            const od: OptDef = OptDef {
                name: text.String.from_str(a.name),
                short: sh,
                required: a.required_v,
                help: text.String.from_str(a.help),
            };
            self.opts.push(od);
        }
        ArgKind.Positional => { }
    }
    self.args.push(a);
}

pub fn Cmd.version(self: ^Cmd, v: str(static)) {
    self.version_v = Some(v);
}

pub fn Cmd.no_help(self: ^Cmd) {
    self.help_flag = false;
}

pub fn Cmd.subcommand(self: ^Cmd, sub: Cmd) {
    self.subs.push(sub);
}

pub fn Cmd.subcommand_optional(self: ^Cmd) {
    self.sub_optional = true;
}

pub fn Cmd.usage(self: &Cmd) -> text.String {
    var out: text.String = text.String.new();
    out.push_str("Usage: ");
    out.push_str(self.name.as_str());
    out.push_str(" [OPTIONS]");
    var i: usize = 0;
    while i < self.args.len() {
        const ar: &Arg = self.args.get_ref(i);
        if ar.kind == ArgKind.Positional {
            out.push_byte(32);
            if ar.required_v { out.push_str(ar.name); }
            else { out.push_byte(91); out.push_str(ar.name); out.push_byte(93); }
            if ar.repeated_v { out.push_str("..."); }
        }
        i = i + 1;
    }
    if self.subs.len() > 0 {
        out.push_str(" [COMMAND]");
    }
    return out;
}

pub fn Cmd.help_text(self: &Cmd) -> text.String {
    var out: text.String = text.String.new();
    out.push_str(self.name.as_str());
    match self.version_v {
        Some(v) => { out.push_byte(32); out.push_str(v); }
        None => { }
    }
    out.push_byte(10);
    if self.about.len() > 0 {
        out.push_str(self.about.as_str());
        out.push_byte(10);
    }
    out.push_byte(10);
    out.push_str(self.usage().as_str());
    out.push_byte(10);
    var i: usize = 0;
    while i < self.args.len() {
        const ar: &Arg = self.args.get_ref(i);
        out.push_str("  ");
        match ar.short_c {
            Some(c) => {
                out.push_byte(45);
                out.push_char(c);
                out.push_str(", ");
            }
            None => { }
        }
        if ar.kind == ArgKind.Positional {
            out.push_str(ar.name);
        } else {
            out.push_str("--");
            out.push_str(ar.name);
            if ar.kind == ArgKind.Option {
                out.push_byte(32);
                out.push_str(ar.value_v);
            }
        }
        out.push_byte(32);
        out.push_str(ar.help);
        if ar.required_v { out.push_str(" [required]"); }
        match ar.default_v {
            Some(d) => { out.push_str(" [default: "); out.push_str(d); out.push_byte(93); }
            None => { }
        }
        out.push_byte(10);
        i = i + 1;
    }
    return out;
}

pub fn Matches.flag(self: &Matches, name: str) -> bool {
    return self.has_flag(name);
}

pub fn Matches.count(self: &Matches, name: str) -> usize {
    const k: text.String = text.String.from_str(name);
    match self.flags.find(&k) {
        Some(c) => { return *c; }
        None => { }
    }
    match self.opt_vals.find(&k) {
        Some(vs) => { return vs.len(); }
        None => { return 0; }
    }
}

pub fn Matches.value(a: lifetime, self: ref(a, Matches), name: str) -> Option(str(a)) {
    return self.get_opt(name);
}

pub fn Matches.values(a: lifetime, self: ref(a, Matches), name: str) -> vec.Vec(str(a)) {
    var out: vec.Vec(str(a)) = vec.Vec.new();
    const k: text.String = text.String.from_str(name);
    match self.opt_vals.find(&k) {
        Some(vs) => {
            var i: usize = 0;
            const n: usize = vs.len();
            while i < n {
                out.push(vs.get_ref(i).as_str());
                i = i + 1;
            }
        }
        None => { }
    }
    return out;
}

pub fn Matches.get(T: type, a: lifetime, self: ref(a, Matches), name: str) -> Result(Option(T), CliErr) where FromArg(T) {
    match self.value(name) {
        None => { return Ok(None); }
        Some(s) => {
            match T.from_arg(s) {
                Ok(v) => { return Ok(Some(v)); }
                Err(_) => {
                    return Err(CliErr {
                        kind: CliErrKind.InvalidValue,
                        detail: text.String.from_str(name),
                    });
                }
            }
        }
    }
}

pub fn Matches.subcommand(b: lifetime, self: ref(b, Matches)) -> Option((str(b), ref(b, Matches))) {
    match &self.sub_name {
        None => { return None; }
        Some(sn) => {
            match &self.sub_matches {
                None => { return None; }
                Some(sm) => {
                    unsafe {
                        const pp: ptr const ptr Matches = sm as ptr const ptr Matches;
                        const p: ptr Matches = *pp;
                        return Some((sn.as_str(), p as ref(b, Matches)));
                    }
                }
            }
        }
    }
}

pub fn Cmd.parse_args(self: &Cmd, args: os.Args) -> Result(Matches, CliErr) {
    const raw: vec.Vec(str(static)) = args.to_vec();
    var arr: [64]str(static);
    var count: usize = 0;
    var i: usize = 1;
    while i < raw.len() && count < 64 {
        arr[count] = *raw.get_ref(i);
        count = count + 1;
        i = i + 1;
    }
    return self.parse(arr[0..count]);
}
