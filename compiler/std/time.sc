// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially RFC-3339 leap-year/timezone
// handling and Duration overflow), and runtime-tested once M6/M8 land.
//
// Spec:         spec/lib/time.md, spec/bindings.md §3
// Bindings:     binding-backed: Instant.now / SystemTime.now (`sc_time_*`),
//               cpu_time (`c_time`); Duration & DateTime are pure Tier 1.
// Revisit for:  M6/M8 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - Duration: normalization invariant nanos < 1_000_000_000; Eq/Ord laws by proof.
//   - DateTime: month in 1..=12, day in 1..=31, hour < 24, minute < 60, sec <= 60;
//     RFC-3339 parse/format round-trip by test(sample(256)).
// ============================================================================

use error = include(std/error.sc);
use rw = include(std/rw.sc);
use fmt = include(std/fmt.sc);
use num = include(std/num.sc);

extern "C" {
    fn sc_time_mono(secs: ptr u64, nanos: ptr u32) -> c_int;
    fn sc_time_wall(secs: ptr i64, nanos: ptr u32, res_ns: ptr u32) -> c_int;
    fn sc_time_local_offset(unix_secs: i64, offset_min: ptr c_int) -> c_int;
    fn clock() -> c_long;
}

pub struct TimeErr {
    pub msg: str(static),
}

pub fn TimeErr.message(a: lifetime, self: ref(a, TimeErr)) -> str(a) {
    return self.msg;
}

satisfy error.Error(TimeErr) {
    const message = TimeErr.message;
}

// ---- Duration (Tier 1, pure) ----

pub struct Duration {
    pub secs: u64,
    pub nanos: u32,
}

const NANOS_PER_SEC: u64 = 1000000000;

pub fn Duration.from_secs(s: u64) -> Duration {
    return Duration { secs: s, nanos: 0 };
}

pub fn Duration.from_millis(ms: u64) -> Duration {
    return Duration { secs: ms / 1000, nanos: ((ms % 1000) * 1000000) as u32 };
}

pub fn Duration.from_micros(us: u64) -> Duration {
    return Duration { secs: us / 1000000, nanos: ((us % 1000000) * 1000) as u32 };
}

pub fn Duration.from_nanos(ns: u64) -> Duration {
    return Duration { secs: ns / NANOS_PER_SEC, nanos: (ns % NANOS_PER_SEC) as u32 };
}

pub fn Duration.as_millis(self: &Duration) -> u64 {
    return self.secs * 1000 + ((self.nanos as u64) / 1000000);
}

pub fn Duration.as_nanos(self: &Duration) -> u64 {
    return self.secs * NANOS_PER_SEC + (self.nanos as u64);
}

pub fn Duration.checked_add(self: &Duration, other: &Duration) -> Option(Duration) {
    var ns: u64 = (self.nanos as u64) + (other.nanos as u64);
    var carry: u64 = 0;
    if ns >= NANOS_PER_SEC {
        ns = ns - NANOS_PER_SEC;
        carry = 1;
    }
    return Some(Duration { secs: self.secs + other.secs + carry, nanos: ns as u32 });
}

pub fn dur_eq(a: &Duration, b: &Duration) -> bool {
    return a.secs == b.secs && a.nanos == b.nanos;
}

pub fn dur_lt(a: &Duration, b: &Duration) -> bool {
    if a.secs != b.secs { return a.secs < b.secs; }
    return a.nanos < b.nanos;
}

pub fn dur_le(a: &Duration, b: &Duration) -> bool {
    return dur_lt(a, b) || dur_eq(a, b);
}

satisfy PartialEq(Duration) { const equals = dur_eq; }
satisfy PartialOrd(Duration) { const lt = dur_lt; const le = dur_le; }

// ---- DateTime (Tier 1, pure) ----

pub struct DateTime {
    pub year: i32,
    pub month: u8,
    pub day: u8,
    pub hour: u8,
    pub minute: u8,
    pub second: u8,
}

pub fn DateTime.parse_rfc3339(s: str) -> Result(DateTime, TimeErr) {
    if s.len < 20 {
        return Err(TimeErr { msg: "rfc3339 string too short" });
    }
    if s[4] != 45 || s[7] != 45 || (s[10] != 84 && s[10] != 116) || s[13] != 58 || s[16] != 58 {
        return Err(TimeErr { msg: "invalid rfc3339 separator" });
    }
    var yr: i32 = 0;
    var mo: u32 = 0;
    var dy: u32 = 0;
    var hr: u32 = 0;
    var mn: u32 = 0;
    var sc: u32 = 0;
    match num.parse_i32(s[0..4]) { Err(_) => { return Err(TimeErr { msg: "bad year" }); } Ok(v) => { yr = v; } }
    match num.parse_u32(s[5..7]) { Err(_) => { return Err(TimeErr { msg: "bad month" }); } Ok(v) => { mo = v; } }
    match num.parse_u32(s[8..10]) { Err(_) => { return Err(TimeErr { msg: "bad day" }); } Ok(v) => { dy = v; } }
    match num.parse_u32(s[11..13]) { Err(_) => { return Err(TimeErr { msg: "bad hour" }); } Ok(v) => { hr = v; } }
    match num.parse_u32(s[14..16]) { Err(_) => { return Err(TimeErr { msg: "bad minute" }); } Ok(v) => { mn = v; } }
    match num.parse_u32(s[17..19]) { Err(_) => { return Err(TimeErr { msg: "bad second" }); } Ok(v) => { sc = v; } }
    if mo < 1 || mo > 12 || dy < 1 || dy > 31 || hr > 23 || mn > 59 || sc > 60 {
        return Err(TimeErr { msg: "rfc3339 field out of range" });
    }
    return Ok(DateTime {
        year: yr,
        month: mo as u8,
        day: dy as u8,
        hour: hr as u8,
        minute: mn as u8,
        second: sc as u8,
    });
}

// ---- Instant & SystemTime (binding-backed: sc_time_*) ----

pub struct Instant {
    ns: u64,
}

pub fn Instant.now() -> Instant {
    var secs: u64 = 0;
    var nanos: u32 = 0;
    unsafe { const _ = sc_time_mono(^secs as ptr u64, ^nanos as ptr u32); }
    return Instant { ns: secs * 1000000000 + (nanos as u64) };
}

pub fn Instant.duration_since(self: &Instant, earlier: &Instant) -> Duration {
    if self.ns <= earlier.ns { return Duration.from_nanos(0); }
    return Duration.from_nanos(self.ns - earlier.ns);
}

pub fn Instant.elapsed(self: &Instant) -> Duration {
    const cur: Instant = Instant.now();
    return cur.duration_since(self);
}

pub struct SystemTime {
    pub secs: i64,
    pub nanos: u32,
}

pub fn SystemTime.now() -> SystemTime {
    var secs: i64 = 0;
    var nanos: u32 = 0;
    var res_ns: u32 = 0;
    unsafe { const _ = sc_time_wall(^secs as ptr i64, ^nanos as ptr u32, ^res_ns as ptr u32); }
    return SystemTime { secs: secs, nanos: nanos };
}

pub fn cpu_time() -> Duration {
    const CLOCKS_PER_SEC: c_long = 1000000;
    unsafe {
        const c: c_long = clock();
        return Duration.from_nanos((c as u64) * 1000000000 / (CLOCKS_PER_SEC as u64));
    }
}
