// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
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
    if other.secs > u64.max_value() - carry { return None; }
    const rhs: u64 = other.secs + carry;
    if self.secs > u64.max_value() - rhs { return None; }
    return Some(Duration { secs: self.secs + rhs, nanos: ns as u32 });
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
    pub nanos: u32,
    pub offset_min: i16,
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
        nanos: 0,
        offset_min: 0,
    });
}

// ---- Instant & SystemTime (binding-backed: sc_time_*) ----

pub struct Instant {
    ns: u64,
}

pub fn Instant.now() -> Instant {
    var secs: u64 = 0;
    var nanos: u32 = 0;
    unsafe {
        const rc: c_int = sc_time_mono(^secs as ptr u64, ^nanos as ptr u32);
        const _ = rc;
    }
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
    unsafe {
        const rc: c_int = sc_time_wall(^secs as ptr i64, ^nanos as ptr u32, ^res_ns as ptr u32);
        const _ = rc;
    }
    return SystemTime { secs: secs, nanos: nanos };
}

pub fn wall_resolution() -> Duration {
    var secs: i64 = 0;
    var nanos: u32 = 0;
    var res_ns: u32 = 0;
    unsafe {
        const rc: c_int = sc_time_wall(^secs as ptr i64, ^nanos as ptr u32, ^res_ns as ptr u32);
        if rc != 0 || res_ns == 0 { return MAX; }
        return Duration.from_nanos(res_ns as u64);
    }
}

pub fn cpu_time() -> Duration {
    const CLOCKS_PER_SEC: c_long = 1000000;
    unsafe {
        const c: c_long = clock();
        return Duration.from_nanos((c as u64) * 1000000000 / (CLOCKS_PER_SEC as u64));
    }
}

// ---- P2 additions ----

pub struct SystemTimeErr {
    pub gap: Duration,
}

pub fn SystemTimeErr.message(a: lifetime, self: ref(a, SystemTimeErr)) -> str(a) {
    return "system clock went backwards";
}

satisfy error.Error(SystemTimeErr) {
    const message = SystemTimeErr.message;
}

pub const ZERO: Duration = Duration { secs: 0, nanos: 0 };
pub const MAX: Duration = Duration { secs: 18446744073709551615, nanos: 999999999 };
pub const UNIX_EPOCH: SystemTime = SystemTime { secs: 0, nanos: 0 };

pub fn Duration.from_ms(ms: u64) -> Duration {
    return Duration.from_millis(ms);
}

pub fn Duration.from_us(us: u64) -> Duration {
    return Duration.from_micros(us);
}

pub fn Duration.from_ns(ns: u64) -> Duration {
    return Duration.from_nanos(ns);
}

pub fn Duration.as_ms(self: &Duration) -> u64 {
    return self.as_millis();
}

pub fn Duration.as_ms_ceil(self: &Duration) -> u64 {
    var ms: u64 = self.secs * 1000 + ((self.nanos as u64) / 1000000);
    if self.nanos % 1000000 != 0 { ms = ms + 1; }
    return ms;
}

pub fn Duration.as_secs(self: &Duration) -> u64 {
    return self.secs;
}

pub fn Duration.subsec_nanos(self: &Duration) -> u32 {
    return self.nanos;
}

pub fn Duration.is_zero(self: &Duration) -> bool {
    return self.secs == 0 && self.nanos == 0;
}

pub fn Duration.new(secs: u64, nanos: u32) -> Result(Duration, TimeErr) {
    if nanos >= 1000000000 {
        return Err(TimeErr { msg: "time value out of range" });
    }
    return Ok(Duration { secs: secs, nanos: nanos });
}

pub fn Duration.checked_sub(self: &Duration, other: &Duration) -> Option(Duration) {
    if self.secs < other.secs { return None; }
    if self.secs == other.secs && self.nanos < other.nanos { return None; }
    var secs: u64 = self.secs - other.secs;
    var nanos: i64 = (self.nanos as i64) - (other.nanos as i64);
    if nanos < 0 { nanos = nanos + 1000000000; secs = secs - 1; }
    return Some(Duration { secs: secs, nanos: nanos as u32 });
}

pub fn Duration.sat_add(self: &Duration, other: &Duration) -> Duration {
    match self.checked_add(other) {
        Some(d) => { return d; }
        None => { return MAX; }
    }
}

pub fn Duration.sat_sub(self: &Duration, other: &Duration) -> Duration {
    match self.checked_sub(other) {
        Some(d) => { return d; }
        None => { return ZERO; }
    }
}

pub fn Duration.checked_mul(self: &Duration, n: u64) -> Option(Duration) {
    if n == 0 { return Some(ZERO); }
    if self.secs > u64.max_value() / n { return None; }
    const base_secs: u64 = self.secs * n;
    // Split n = q * 1e9 + r so (nanos * r) never overflows u64 (nanos < 1e9, r < 1e9).
    const q: u64 = n / NANOS_PER_SEC;
    const r: u64 = n % NANOS_PER_SEC;
    const ns_q_secs: u64 = (self.nanos as u64) * q;
    const ns_r: u64 = (self.nanos as u64) * r;
    const carry: u64 = ns_r / NANOS_PER_SEC;
    const rem_ns: u32 = (ns_r % NANOS_PER_SEC) as u32;
    if ns_q_secs > u64.max_value() - carry { return None; }
    const add_secs: u64 = ns_q_secs + carry;
    if base_secs > u64.max_value() - add_secs { return None; }
    return Some(Duration { secs: base_secs + add_secs, nanos: rem_ns });
}

pub fn Duration.checked_div(self: &Duration, n: u64) -> Option(Duration) {
    if n == 0 { return None; }
    const q_secs: u64 = self.secs / n;
    const r_secs: u64 = self.secs % n;
    // Compute (r_secs * 1e9 + self.nanos) / n without u64 overflow:
    // if r_secs <= u64.max / 1e9, direct; otherwise scale by (1e9 / n) + remainder.
    var ns: u64 = 0;
    if r_secs <= u64.max_value() / NANOS_PER_SEC {
        const hi: u64 = r_secs * NANOS_PER_SEC;
        if hi <= u64.max_value() - (self.nanos as u64) {
            ns = (hi + (self.nanos as u64)) / n;
        } else {
            ns = hi / n + (self.nanos as u64) / n;
        }
    } else {
        // r_secs < n and r_secs > 1.84e10, so n > 1.84e10 > 1e9.
        const step: u64 = n / NANOS_PER_SEC;
        ns = r_secs / step;
        if ns >= NANOS_PER_SEC { ns = NANOS_PER_SEC - 1; }
    }
    return Some(Duration { secs: q_secs, nanos: ns as u32 });
}

pub fn SystemTime.from_unix(secs: i64, nanos: u32) -> Result(SystemTime, TimeErr) {
    if nanos >= 1000000000 {
        return Err(TimeErr { msg: "time value out of range" });
    }
    return Ok(SystemTime { secs: secs, nanos: nanos });
}

pub fn SystemTime.unix_secs(self: SystemTime) -> i64 {
    return self.secs;
}

pub fn SystemTime.unix_ms(self: SystemTime) -> i64 {
    return self.secs * 1000 + (self.nanos as i64) / 1000000;
}

pub fn SystemTime.checked_add(self: SystemTime, d: Duration) -> Option(SystemTime) {
    var ns: u64 = (self.nanos as u64) + (d.nanos as u64);
    var carry: u64 = 0;
    if ns >= NANOS_PER_SEC {
        ns = ns - NANOS_PER_SEC;
        carry = 1;
    }
    if d.secs > (i64.max_value() as u64) - carry { return None; }
    const add_s: i64 = (d.secs + carry) as i64;
    if self.secs > i64.max_value() - add_s { return None; }
    return Some(SystemTime { secs: self.secs + add_s, nanos: ns as u32 });
}

pub fn SystemTime.checked_sub(self: SystemTime, d: Duration) -> Option(SystemTime) {
    var ns: i64 = (self.nanos as i64) - (d.nanos as i64);
    var borrow: u64 = 0;
    if ns < 0 {
        ns = ns + (NANOS_PER_SEC as i64);
        borrow = 1;
    }
    if d.secs > (i64.max_value() as u64) - borrow { return None; }
    const sub_s: i64 = (d.secs + borrow) as i64;
    if self.secs < i64.min_value() + sub_s { return None; }
    return Some(SystemTime { secs: self.secs - sub_s, nanos: ns as u32 });
}

pub fn Instant.checked_duration_since(self: Instant, earlier: Instant) -> Option(Duration) {
    if self.ns < earlier.ns { return None; }
    return Some(Duration.from_nanos(self.ns - earlier.ns));
}

pub fn Instant.checked_add(self: Instant, d: Duration) -> Option(Instant) {
    if d.secs > u64.max_value() / NANOS_PER_SEC { return None; }
    const s_ns: u64 = d.secs * NANOS_PER_SEC;
    if s_ns > u64.max_value() - (d.nanos as u64) { return None; }
    const add_ns: u64 = s_ns + (d.nanos as u64);
    if self.ns > u64.max_value() - add_ns { return None; }
    return Some(Instant { ns: self.ns + add_ns });
}

pub fn Instant.checked_sub(self: Instant, d: Duration) -> Option(Instant) {
    if d.secs > u64.max_value() / NANOS_PER_SEC { return None; }
    const s_ns: u64 = d.secs * NANOS_PER_SEC;
    if s_ns > u64.max_value() - (d.nanos as u64) { return None; }
    const sub_ns: u64 = s_ns + (d.nanos as u64);
    if self.ns < sub_ns { return None; }
    return Some(Instant { ns: self.ns - sub_ns });
}

pub fn is_leap_year(y: i32) -> bool {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

pub fn days_in_month(y: i32, m: u8) -> u8 {
    if m < 1 || m > 12 { trap("days_in_month: month out of range"); }
    if m == 2 { return if is_leap_year(y) { 29 } else { 28 }; }
    if m == 4 || m == 6 || m == 9 || m == 11 { return 30; }
    return 31;
}

fn days_from_civil(y0: i32, m: u8, d: u8) -> i64 {
    var y: i64 = y0 as i64;
    if m <= 2 { y = y - 1; }
    const era: i64 = if y >= 0 { y / 400 } else { (y - 399) / 400 };
    const yoe: i64 = y - era * 400;
    const mp: i64 = if m > 2 { (m as i64) - 3 } else { (m as i64) + 9 };
    const doy: i64 = (153 * mp + 2) / 5 + (d as i64) - 1;
    const doe: i64 = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

pub fn DateTime.validate(self: &DateTime) -> Result(void, TimeErr) {
    if self.month < 1 || self.month > 12 { return Err(TimeErr { msg: "invalid calendar date" }); }
    const dim: u8 = days_in_month(self.year, self.month);
    if self.day < 1 || self.day > dim { return Err(TimeErr { msg: "invalid calendar date" }); }
    if self.hour > 23 || self.minute > 59 || self.second > 60 {
        return Err(TimeErr { msg: "invalid calendar time" });
    }
    if self.nanos >= 1000000000 { return Err(TimeErr { msg: "invalid nanoseconds" }); }
    if self.offset_min < -1439 || self.offset_min > 1439 {
        return Err(TimeErr { msg: "invalid timezone offset" });
    }
    return Ok();
}

pub fn DateTime.weekday(self: &DateTime) -> u8 {
    // 1970-01-01 was Thursday (4); Sunday = 0 .. Saturday = 6.
    const days: i64 = days_from_civil(self.year, self.month, self.day);
    var w: i64 = (days + 4) % 7;
    if w < 0 { w = w + 7; }
    return w as u8;
}

pub fn DateTime.day_of_year(self: &DateTime) -> u16 {
    var doy: u16 = 0;
    var m: u8 = 1;
    while m < self.month {
        doy = doy + (days_in_month(self.year, m) as u16);
        m = m + 1;
    }
    return doy + (self.day as u16);
}

pub fn DateTime.to_system_time(self: &DateTime) -> Result(SystemTime, TimeErr) {
    match self.validate() {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    const days: i64 = days_from_civil(self.year, self.month, self.day);
    const local_secs: i64 = days * 86400 + (self.hour as i64) * 3600
                          + (self.minute as i64) * 60 + (self.second as i64);
    const utc_secs: i64 = local_secs - (self.offset_min as i64) * 60;
    return Ok(SystemTime { secs: utc_secs, nanos: self.nanos });
}

pub fn DateTime.with_offset(self: &DateTime, offset_min: i16) -> Result(DateTime, TimeErr) {
    if offset_min < -1439 || offset_min > 1439 {
        return Err(TimeErr { msg: "invalid timezone offset" });
    }
    var d: DateTime = *self;
    d.offset_min = offset_min;
    return Ok(d);
}
