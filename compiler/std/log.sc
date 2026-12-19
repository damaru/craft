// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M6 stdlib prototype pass and MUST be
// reviewed, audited against spec/lib/log.md, and runtime-tested once M7/M8 land.
//
// REVISIT-M7-RULES:
//   - Level ordering laws: Trace < Debug < Info < Warn < Error (by proof).
//   - Level.cmp satisfies strict total order (irreflexive, antisymmetric,
//     transitive) by proof on level_rank(l).
//   - Note: global logger state uses atomic/mutex interior mutability and is
//     excluded from `by proof` (spec/rules.md §C.5).
// ============================================================================

use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use text = include(std/str.sc);
use io = include(std/io.sc);
use meta = include(std/meta.sc);
use atomic = include(std/atomic.sc);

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

pub fn Level.as_str(self: Level) -> str(static) {
    match self {
        Level.Trace => { return "TRACE"; }
        Level.Debug => { return "DEBUG"; }
        Level.Info  => { return "INFO"; }
        Level.Warn  => { return "WARN"; }
        Level.Error => { return "ERROR"; }
    }
}

// TODO(M7-RULES): PartialOrd / Ord laws by proof on level_rank (PartialEq/Eq
// are auto-provided by the compiler for fieldless enum Level).
pub fn Level.lt(a: &Level, b: &Level) -> bool {
    return level_rank(*a) < level_rank(*b);
}

pub fn Level.le(a: &Level, b: &Level) -> bool {
    return level_rank(*a) <= level_rank(*b);
}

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
    return f.write_str(self.as_str());
}

// ---- Log record & Sink requirement ----

pub struct Record(a: lifetime) {
    pub level: Level,
    pub target: str(a),
    pub msg: str(a),
    pub at: meta.Location,
}

pub requirement Sink(S: type) {
    fn emit(a: lifetime, self: ^S, rec: &Record(a)) -> void;
    fn flush(self: ^S) -> void;
}

// ---- Built-in sinks ----

pub struct StderrSink {
    min_level: Level,
}

pub fn StderrSink.new(min_level: Level) -> StderrSink {
    return StderrSink { min_level: min_level };
}

pub fn StderrSink.emit(a: lifetime, self: ^StderrSink, rec: &Record(a)) -> void {
    if level_rank(rec.level) < level_rank(self.min_level) { return; }
    var out: io.Stderr = io.stderr();
    const _ = rw.write_str(^out, "[");
    const _ = rw.write_str(^out, rec.level.as_str());
    const _ = rw.write_str(^out, "] ");
    if rec.target.len > 0 {
        const _ = rw.write_str(^out, rec.target);
        const _ = rw.write_str(^out, ": ");
    }
    const _ = rw.write_str(^out, rec.msg);
    const _ = rw.write_str(^out, "\n");
}

pub fn StderrSink.flush(self: ^StderrSink) -> void {
    const _ = self.min_level;
    var out: io.Stderr = io.stderr();
    const _ = out.flush();
}

satisfy Sink(StderrSink) {
    const emit = StderrSink.emit;
    const flush = StderrSink.flush;
}

pub struct NullSink {
    _unused: u8,
}

pub fn NullSink.new() -> NullSink { return NullSink { _unused: 0 }; }
pub fn NullSink.emit(a: lifetime, self: ^NullSink, rec: &Record(a)) -> void {
    const _ = self._unused;
    const _ = rec.level;
}
pub fn NullSink.flush(self: ^NullSink) -> void { const _ = self._unused; }

satisfy Sink(NullSink) {
    const emit = NullSink.emit;
    const flush = NullSink.flush;
}

// ---- Generic Logger ----

pub struct Logger(S: type) where Sink(S) {
    min_level: Level,
    sink: S,
    dropped_count: atomic.Atomic(u64),
}

pub fn Logger(S: type).new(min_level: Level, sink: S) -> Logger(S) where Sink(S) {
    return Logger {
        min_level: min_level,
        sink: sink,
        dropped_count: atomic.Atomic.new(0 as u64),
    };
}

pub fn Logger(S: type).log(a: lifetime, self: ^Logger(S), level: Level, target: str(a), msg: str(a), at: meta.Location) -> void where Sink(S) {
    if level_rank(level) < level_rank(self.min_level) { return; }
    const rec: Record(a) = Record { level: level, target: target, msg: msg, at: at };
    Sink.emit(^(*self).sink, &rec);
}

pub fn Logger(S: type).flush(self: ^Logger(S)) -> void where Sink(S) {
    Sink.flush(^(*self).sink);
}

pub fn Logger(S: type).dropped(self: &Logger(S)) -> u64 where Sink(S) {
    return self.dropped_count.load(atomic.Ordering.Relaxed);
}

// ---- Convenience free functions (default stderr) ----

fn emit_default(level: Level, target: str, msg: str) -> void {
    var s: StderrSink = StderrSink.new(Level.Trace);
    const rec: Record(_) = Record {
        level: level,
        target: target,
        msg: msg,
        at: meta.Location { file: "", line: 0, col: 0 },
    };
    s.emit(&rec);
}

pub fn trace(target: str, msg: str) -> void { emit_default(Level.Trace, target, msg); }
pub fn debug(target: str, msg: str) -> void { emit_default(Level.Debug, target, msg); }
pub fn info(target: str, msg: str) -> void  { emit_default(Level.Info, target, msg); }
pub fn warn(target: str, msg: str) -> void  { emit_default(Level.Warn, target, msg); }
// TODO(CB-015): spec/lib/log.md names this `log.error`, but `error` is a
// prelude name (E209). Rename back once module-qualified prelude shadowing
// is permitted.
pub fn err(target: str, msg: str) -> void   { emit_default(Level.Error, target, msg); }
