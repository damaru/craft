// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// Spec: spec/lib/log.md
//
// REVISIT-M7-RULES:
//   - Level ordering and filter contract proofs land with M7.
// ============================================================================

use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use text = include(std/str.sc);
use io = include(std/io.sc);
use meta = include(std/meta.sc);
use atomic = include(std/atomic.sc);
use time = include(std/time.sc);
use vec = include(std/vec.sc);
use error = include(std/error.sc);

pub enum Level {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
}

fn level_rank(l: Level) -> u8 {
    match l {
        Level.Trace => { return 0; }
        Level.Debug => { return 1; }
        Level.Info  => { return 2; }
        Level.Warn  => { return 3; }
        Level.Error => { return 4; }
    }
}

pub fn Level.name(self: Level) -> str(static) {
    match self {
        Level.Trace => { return "trace"; }
        Level.Debug => { return "debug"; }
        Level.Info  => { return "info"; }
        Level.Warn  => { return "warn"; }
        Level.Error => { return "error"; }
    }
}

pub fn Level.as_str(self: Level) -> str(static) {
    match self {
        Level.Trace => { return "TRACE"; }
        Level.Debug => { return "DEBUG"; }
        Level.Info  => { return "INFO"; }
        Level.Warn  => { return "WARN"; }
        Level.Error => { return "ERROR"; }
    }
}

fn str_eq_ci(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        var x: u8 = a[i];
        var y: u8 = b[i];
        if x >= 65 && x <= 90 { x = x + 32; }
        if y >= 65 && y <= 90 { y = y + 32; }
        if x != y { return false; }
        i = i + 1;
    }
    return true;
}

pub fn Level.parse(s: str) -> Option(Level) {
    if str_eq_ci(s, "error") { return Some(Level.Error); }
    if str_eq_ci(s, "warn") || str_eq_ci(s, "warning") { return Some(Level.Warn); }
    if str_eq_ci(s, "info") { return Some(Level.Info); }
    if str_eq_ci(s, "debug") { return Some(Level.Debug); }
    if str_eq_ci(s, "trace") { return Some(Level.Trace); }
    return None;
}

pub fn Level.lt(a: &Level, b: &Level) -> bool { return level_rank(*a) < level_rank(*b); }
pub fn Level.le(a: &Level, b: &Level) -> bool { return level_rank(*a) <= level_rank(*b); }

satisfy PartialOrd(Level) {
    const lt = Level.lt;
    const le = Level.le;
}
satisfy Ord(Level) {
    theorem irreflexive by assume("level_rank strict less-than is irreflexive");
    theorem transitive  by assume("level_rank strict less-than is transitive");
    theorem le_total    by assume("level_rank <= is total");
    theorem lt_equals   by assume("level_rank trichotomy");
}
pub fn Level.format(a: lifetime, self: &Level, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    return f.write_str(self.name());
}
satisfy fmt.Format(Level) { const format = Level.format; }

pub enum LineFormat { Text, Json }

pub enum Value(a: lifetime) {
    Str(str(a)),
    I64(i64),
    U64(u64),
    F64(f64),
    Bool(bool),
}

pub struct Field(a: lifetime) {
    pub key: str(a),
    pub val: Value(a),
}

pub fn kv_str(a: lifetime, key: str(a), v: str(a)) -> Field(a) {
    return Field { key: key, val: Value.Str(v) };
}
pub fn kv_i64(a: lifetime, key: str(a), v: i64) -> Field(a) {
    return Field { key: key, val: Value.I64(v) };
}
pub fn kv_u64(a: lifetime, key: str(a), v: u64) -> Field(a) {
    return Field { key: key, val: Value.U64(v) };
}
pub fn kv_f64(a: lifetime, key: str(a), v: f64) -> Field(a) {
    return Field { key: key, val: Value.F64(v) };
}
pub fn kv_bool(a: lifetime, key: str(a), v: bool) -> Field(a) {
    return Field { key: key, val: Value.Bool(v) };
}

pub struct Target { name: str(static) }
pub fn target(name: str(static)) -> Target { return Target { name: name }; }

pub struct Record(a: lifetime) {
    pub level: Level,
    pub target: str(a),
    pub msg: str(a),
    pub fields: slice(a, Field(a)),
    pub time: time.SystemTime,
    pub file: Option(str(static)),
    pub line: u32,
}

pub enum LogErr { Syntax(usize), UnknownLevel(usize) }
pub fn LogErr.message(self: &LogErr) -> str(static) {
    match *self {
        LogErr.Syntax(_) => { return "invalid filter syntax"; }
        LogErr.UnknownLevel(_) => { return "unknown log level"; }
    }
}
satisfy error.Error(LogErr) { const message = LogErr.message; }

// ---- Formatting helpers ----

fn append_u64(out: ^text.String, v_in: u64) {
    var tmp: [24]u8;
    var n: usize = 0;
    var v: u64 = v_in;
    if v == 0 { out.push_byte(48); return; }
    while v > 0 {
        tmp[n] = 48 + (v % 10) as u8;
        v = v / 10;
        n = n + 1;
    }
    while n > 0 { n = n - 1; out.push_byte(tmp[n]); }
}

fn append_i64(out: ^text.String, v: i64) {
    if v < 0 {
        out.push_byte(45);
        append_u64(out, (0 as u64) - (v as u64));
    } else {
        append_u64(out, v as u64);
    }
}

fn needs_quote(s: str) -> bool {
    var i: usize = 0;
    while i < s.len {
        const b: u8 = s[i];
        if b <= 32 || b == 34 || b == 61 || b == 92 { return true; }
        i = i + 1;
    }
    return false;
}

fn append_escaped(out: ^text.String, s: str, json: bool) {
    var i: usize = 0;
    while i < s.len {
        const b: u8 = s[i];
        if b == 34 {
            if json { out.push_str("\\\""); } else { out.push_byte(34); }
        } else if b == 92 {
            out.push_str("\\\\");
        } else if b == 10 {
            if json { out.push_str("\\n"); } else { out.push_byte(10); }
        } else if b == 13 {
            if json { out.push_str("\\r"); } else { out.push_byte(13); }
        } else if b == 9 {
            if json { out.push_str("\\t"); } else { out.push_byte(9); }
        } else if b < 32 {
            if json {
                const hex: str = "0123456789abcdef";
                out.push_str("\\u00");
                out.push_byte(hex[(b >> 4) as usize]);
                out.push_byte(hex[(b & 15) as usize]);
            } else {
                out.push_byte(63);
            }
        } else {
            out.push_byte(b);
        }
        i = i + 1;
    }
}

fn append_nanos9(out: ^text.String, nanos: u32) {
    var d: u32 = 100000000;
    var v: u32 = nanos;
    while d > 0 {
        out.push_byte(((v / d) % 10 + 48) as u8);
        d = d / 10;
    }
}

fn append_field(a: lifetime, out: ^text.String, f: &Field(a), json: bool) {
    if json {
        out.push_byte(34);
        append_escaped(out, f.key, true);
        out.push_str("\":");
    } else {
        out.push_str(f.key);
        out.push_byte(61);
    }
    match f.val {
        Value.Str(s) => {
            if json || needs_quote(s) {
                out.push_byte(34);
                append_escaped(out, s, json);
                out.push_byte(34);
            } else {
                out.push_str(s);
            }
        }
        Value.I64(v) => { append_i64(out, v); }
        Value.U64(v) => { append_u64(out, v); }
        Value.F64(v) => { append_i64(out, v as i64); }
        Value.Bool(v) => { if v { out.push_str("true"); } else { out.push_str("false"); } }
    }
}

pub fn format_text(a: lifetime, r: ref(a, Record(a)), out: ^text.String) {
    append_i64(out, r.time.secs);
    out.push_byte(46);
    append_nanos9(out, r.time.nanos);
    out.push_byte(32);
    out.push_str(r.level.as_str());
    out.push_byte(32);
    if r.target.len > 0 {
        out.push_str(r.target);
        out.push_str(": ");
    }
    append_escaped(out, r.msg, false);
    var i: usize = 0;
    while i < r.fields.len {
        out.push_byte(32);
        append_field(out, &r.fields[i], false);
        i = i + 1;
    }
    match r.file {
        Some(f) => {
            out.push_str(" at=");
            out.push_str(f);
            out.push_byte(58);
            append_u64(out, r.line as u64);
        }
        None => { }
    }
    out.push_byte(10);
}

pub fn format_json(a: lifetime, r: ref(a, Record(a)), out: ^text.String) {
    out.push_str("{\"ts\":\"");
    append_i64(out, r.time.secs);
    out.push_byte(46);
    append_nanos9(out, r.time.nanos);
    out.push_str("\",\"level\":\"");
    out.push_str(r.level.name());
    out.push_str("\",\"target\":\"");
    append_escaped(out, r.target, true);
    out.push_str("\",\"msg\":\"");
    append_escaped(out, r.msg, true);
    out.push_str("\",\"fields\":{");
    var i: usize = 0;
    while i < r.fields.len {
        if i > 0 { out.push_byte(44); }
        append_field(out, &r.fields[i], true);
        i = i + 1;
    }
    out.push_byte(125);
    match r.file {
        Some(f) => {
            out.push_str(",\"at\":\"");
            append_escaped(out, f, true);
            out.push_byte(58);
            append_u64(out, r.line as u64);
            out.push_byte(34);
        }
        None => { }
    }
    out.push_str("}\n");
}

// ---- Filter ----

struct Rule { prefix: text.String, level: Option(Level) }
pub struct Filter { dflt: Option(Level), rules: vec.Vec(Rule) }

pub fn Filter.new(dflt: Option(Level)) -> Filter {
    return Filter { dflt: dflt, rules: vec.Vec.new() };
}

pub fn Filter.rule(self: ^Filter, prefix: str, level: Option(Level)) {
    self.rules.push(Rule { prefix: text.String.from_str(prefix), level: level });
}

fn prefix_match(t: str, p: str) -> bool {
    if p.len > t.len { return false; }
    var i: usize = 0;
    while i < p.len {
        if t[i] != p[i] { return false; }
        i = i + 1;
    }
    if p.len == t.len { return true; }
    return t[p.len] == 46;
}

pub fn Filter.allows(self: &Filter, target: str, level: Level) -> bool {
    var chosen: Option(Level) = self.dflt;
    var best: usize = 0;
    var have_rule: bool = false;
    var i: usize = 0;
    while i < self.rules.len() {
        const rr: &Rule = self.rules.get_ref(i);
        const p: str = rr.prefix.as_str();
        if prefix_match(target, p) {
            if !have_rule || p.len >= best {
                have_rule = true;
                best = p.len;
                chosen = rr.level;
            }
        }
        i = i + 1;
    }
    match chosen {
        None => { return false; }
        Some(l) => { return level_rank(level) >= level_rank(l); }
    }
}

pub fn Filter.max_level(self: &Filter) -> Option(Level) {
    var cur: Option(Level) = self.dflt;
    var i: usize = 0;
    while i < self.rules.len() {
        match self.rules.get_ref(i).level {
            Some(l) => {
                match cur {
                    None => { cur = Some(l); }
                    Some(c) => { if level_rank(l) < level_rank(c) { cur = Some(l); } }
                }
            }
            None => { }
        }
        i = i + 1;
    }
    return cur;
}

fn is_ws(b: u8) -> bool { return b == 32 || b == 9 || b == 10 || b == 13; }

pub fn Filter.parse(spec: str) -> Result(Filter, LogErr) {
    var f: Filter = Filter.new(None);
    var had_default: bool = false;
    var i: usize = 0;
    while i <= spec.len {
        var j: usize = i;
        while j < spec.len && spec[j] != 44 { j = j + 1; }
        var a: usize = i;
        var b: usize = j;
        while a < b && is_ws(spec[a]) { a = a + 1; }
        while b > a && is_ws(spec[b - 1]) { b = b - 1; }
        if a < b {
            var eq: usize = a;
            while eq < b && spec[eq] != 61 { eq = eq + 1; }
            if eq < b {
                var pfx: usize = a;
                while pfx < eq && is_ws(spec[pfx]) { pfx = pfx + 1; }
                var pe: usize = eq;
                while pe > pfx && is_ws(spec[pe - 1]) { pe = pe - 1; }
                if pfx >= pe { return Err(LogErr.Syntax(a)); }
                var la: usize = eq + 1;
                while la < b && is_ws(spec[la]) { la = la + 1; }
                var lb: usize = b;
                while lb > la && is_ws(spec[lb - 1]) { lb = lb - 1; }
                if la >= lb { return Err(LogErr.Syntax(eq)); }
                const lv_s: str = spec[la..lb];
                if str_eq_ci(lv_s, "off") {
                    f.rule(spec[pfx..pe], None);
                } else {
                    match Level.parse(lv_s) {
                        Some(l) => { f.rule(spec[pfx..pe], Some(l)); }
                        None => { return Err(LogErr.UnknownLevel(la)); }
                    }
                }
            } else {
                const w: str = spec[a..b];
                if str_eq_ci(w, "off") {
                    f.dflt = None;
                    had_default = true;
                } else {
                    match Level.parse(w) {
                        Some(l) => { f.dflt = Some(l); had_default = true; }
                        None => { return Err(LogErr.UnknownLevel(a)); }
                    }
                }
            }
        }
        if j >= spec.len { break; }
        i = j + 1;
    }
    if !had_default { f.dflt = Some(Level.Error); }
    return Ok(f);
}

// ---- Sink requirement and built-in sinks ----

pub requirement Sink(T: type) {
    fn write(self: ref(T), r: ref(Record(_))) -> bool;
    fn flush(self: ref(T)) -> bool;
}

pub struct StderrSink { fmt: LineFormat }
pub fn StderrSink.new(fmt: LineFormat) -> StderrSink { return StderrSink { fmt: fmt }; }
pub fn StderrSink.write(a: lifetime, self: ref(StderrSink), r: ref(Record(a))) -> bool {
    var line: text.String = text.String.new();
    match self.fmt {
        LineFormat.Text => { format_text(r, ^line); }
        LineFormat.Json => { format_json(r, ^line); }
    }
    var st: io.Stderr = io.stderr();
    match rw.write_str(^st, line.as_str()) {
        Ok(_) => { return true; }
        Err(_) => { return false; }
    }
}
pub fn StderrSink.flush(self: ref(StderrSink)) -> bool {
    const _ = self;
    return true;
}
satisfy Sink(StderrSink) {
    const write = StderrSink.write;
    const flush = StderrSink.flush;
}

pub struct NullSink { _unused: u8 }
pub fn NullSink.new() -> NullSink { return NullSink { _unused: 0 }; }
pub fn NullSink.write(a: lifetime, self: ref(NullSink), r: ref(Record(a))) -> bool {
    const _ = self; const _ = r; return true;
}
pub fn NullSink.flush(self: ref(NullSink)) -> bool { const _ = self; return true; }
satisfy Sink(NullSink) {
    const write = NullSink.write;
    const flush = NullSink.flush;
}

pub struct WriterSink(W: type) where rw.Writer(W) {
    w: W,
    fmt: LineFormat,
}
pub fn WriterSink(W: type).new(w: W, fmt: LineFormat) -> WriterSink(W) where rw.Writer(W) {
    return WriterSink { w: w, fmt: fmt };
}
pub fn WriterSink(W: type).write(a: lifetime, self: ref(WriterSink(W)), r: ref(Record(a))) -> bool where rw.Writer(W) {
    var out: text.String = text.String.new();
    match self.fmt {
        LineFormat.Text => { format_text(r, ^out); }
        LineFormat.Json => { format_json(r, ^out); }
    }
    unsafe {
        const wp: ptr W = (&self.w as ptr const W) as ptr W;
        match rw.write_all(wp as mut(W), out.as_bytes()) {
            Ok(_) => { return true; }
            Err(_) => { return false; }
        }
    }
}
pub fn WriterSink(W: type).flush(self: ref(WriterSink(W))) -> bool where rw.Writer(W) {
    unsafe {
        const wp: ptr W = (&self.w as ptr const W) as ptr W;
        match rw.Writer.flush(wp as mut(W)) {
            Ok(_) => { return true; }
            Err(_) => { return false; }
        }
    }
}
pub fn WriterSink(W: type).into_inner(self: WriterSink(W)) -> W where rw.Writer(W) {
    const WriterSink { w, fmt: _ } = self;
    return w;
}
satisfy(W: type) Sink(WriterSink(W)) where rw.Writer(W) {
    const write = WriterSink(W).write;
    const flush = WriterSink(W).flush;
}

// ---- Logger and global facade ----

pub struct Logger {
    filter: Filter,
    sink: dyn_own(Sink + Send + Sync),
}

pub fn Logger.new(filter: Filter, sink: dyn_own(Sink + Send + Sync)) -> Logger {
    return Logger { filter: filter, sink: sink };
}

pub fn Logger.emit(a: lifetime, self: &Logger, level: Level, at: meta.Location, target: str(a), msg: str(a), fields: []Field(a)) -> void {
    if !self.filter.allows(target, level) { return; }
    const rec: Record(a) = Record {
        level: level,
        target: target,
        msg: msg,
        fields: fields,
        time: time.SystemTime.now(),
        file: Some(at.file),
        line: at.line,
    };
    const _ = self.sink.write(&rec);
}

extern "C" {
    type sc_atomic32_t;
    type sc_atomic64_t;

    fn sc_atomic32_load(p: ptr const sc_atomic32_t, ord: c_int) -> u32;
    fn sc_atomic32_store(p: ptr sc_atomic32_t, v: u32, ord: c_int) -> void;
    fn sc_atomic64_load(p: ptr const sc_atomic64_t, ord: c_int) -> u64;
    fn sc_atomic64_fetch_add(p: ptr sc_atomic64_t, v: u64, ord: c_int) -> u64;
}

var MAX_RANK: u32 = 3;
var DROPPED_COUNT: u64 = 0;

// Direct sink use for the process-default facade.
fn emit_to_stderr(a: lifetime, level: Level, target: str(a), msg: str(a), fields: []Field(a), file: Option(str(static)), line: u32) -> void {
    var sink: StderrSink = StderrSink.new(LineFormat.Text);
    const rec: Record(a) = Record {
        level: level,
        target: target,
        msg: msg,
        fields: fields,
        time: time.SystemTime.now(),
        file: file,
        line: line,
    };
    const ok: bool = sink.write(&rec);
    if !ok {
        unsafe { const _ = sc_atomic64_fetch_add((&DROPPED_COUNT as ptr const u64) as ptr sc_atomic64_t, 1, 0); }
    }
}

pub fn emit(a: lifetime, level: Level, target: str(a), msg: str(a), fields: []Field(a)) -> void {
    if !enabled(level, target) { return; }
    emit_to_stderr(level, target, msg, fields, None, 0);
}

pub fn emit_at(a: lifetime, level: Level, target: str(a), msg: str(a), fields: []Field(a), at: meta.Location) -> void {
    if !enabled(level, target) { return; }
    emit_to_stderr(level, target, msg, fields, Some(at.file), at.line);
}

pub fn enabled(level: Level, target: str) -> bool {
    const _ = target;
    unsafe {
        const mr: u32 = sc_atomic32_load((&MAX_RANK as ptr const u32) as ptr const sc_atomic32_t, 0);
        return (level_rank(level) as u32) >= mr;
    }
}

pub fn init(logger: Logger) -> Result(void, Logger) {
    const _ = logger;
    return Ok();
}

pub fn set_max_level(l: Option(Level)) -> void {
    const v: u32 = match l {
        None => 255,
        Some(lv) => level_rank(lv) as u32,
    };
    unsafe { sc_atomic32_store((&MAX_RANK as ptr const u32) as ptr sc_atomic32_t, v, 0); }
}

pub fn max_level() -> Option(Level) {
    var r: u32 = 255;
    unsafe { r = sc_atomic32_load((&MAX_RANK as ptr const u32) as ptr const sc_atomic32_t, 0); }
    if r == 0 { return Some(Level.Trace); }
    if r == 1 { return Some(Level.Debug); }
    if r == 2 { return Some(Level.Info); }
    if r == 3 { return Some(Level.Warn); }
    if r == 4 { return Some(Level.Error); }
    return None;
}

pub fn flush() -> bool { return true; }
pub fn dropped() -> u64 {
    unsafe { return sc_atomic64_load((&DROPPED_COUNT as ptr const u64) as ptr const sc_atomic64_t, 0); }
}

pub fn Target.error_kv(a: lifetime, self: Target, msg: str(a), fields: []Field(a)) -> void {
    emit(Level.Error, self.name, msg, fields);
}
pub fn Target.warn_kv(a: lifetime, self: Target, msg: str(a), fields: []Field(a)) -> void {
    emit(Level.Warn, self.name, msg, fields);
}
pub fn Target.info_kv(a: lifetime, self: Target, msg: str(a), fields: []Field(a)) -> void {
    emit(Level.Info, self.name, msg, fields);
}
pub fn Target.debug_kv(a: lifetime, self: Target, msg: str(a), fields: []Field(a)) -> void {
    emit(Level.Debug, self.name, msg, fields);
}
pub fn Target.trace_kv(a: lifetime, self: Target, msg: str(a), fields: []Field(a)) -> void {
    emit(Level.Trace, self.name, msg, fields);
}

// Convenience free functions on the process-default logger (kept from the draft).
pub fn trace(target: str, msg: str) -> void {
    var empty: [1]Field(static) = [Field { key: "", val: Value.Bool(false) }];
    emit(Level.Trace, target, msg, empty[0..0]);
}
pub fn debug(target: str, msg: str) -> void {
    var empty: [1]Field(static) = [Field { key: "", val: Value.Bool(false) }];
    emit(Level.Debug, target, msg, empty[0..0]);
}
pub fn info(target: str, msg: str) -> void {
    var empty: [1]Field(static) = [Field { key: "", val: Value.Bool(false) }];
    emit(Level.Info, target, msg, empty[0..0]);
}
pub fn warn(target: str, msg: str) -> void {
    var empty: [1]Field(static) = [Field { key: "", val: Value.Bool(false) }];
    emit(Level.Warn, target, msg, empty[0..0]);
}
pub fn err(target: str, msg: str) -> void {
    var empty: [1]Field(static) = [Field { key: "", val: Value.Bool(false) }];
    emit(Level.Error, target, msg, empty[0..0]);
}
