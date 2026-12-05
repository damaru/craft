# std/time: durations, monotonic and wall-clock time, RFC-3339

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 1 (no allocator; Q171). The pure parts (`Duration`, `DateTime`, calendar arithmetic, formatting into a `Writer` and parsing) need no OS and no allocation. The clocks are **binding-backed** items: `Instant.now` and `SystemTime.now` (OS family `sc_time_*`, §9), and `cpu_time` (target capability `c_time`, `spec/bindings.md` §1.4). Importing the module is never E214; using one of them without its binding or capability is (Q171, Q172, L-time-6).
Anchor: `spec/language.md` §5 (duration literals, Q112) and `spec/concurrency.md` §2, §4 (`scope timeout`, `sleep`, `select timeout` take `u64` milliseconds) are normative for how a duration is written and passed; this file must agree with them
Depends on: `std/rw` (`Writer`, `IoErr`), `std/error`, `std/target`, `std/hash` (`Hash`), `std/fmt` (`Format`); the OS binding contract is `spec/bindings.md` §3
Replaces: `<time.h>` (`time`, `clock`, `difftime`, `gmtime`, `localtime`, `strftime`, `mktime`), POSIX `clock_gettime`

## 2. Purpose and scope

`std/time` provides `Duration` (a span), `Instant` (a monotonic point), `SystemTime` (a wall-clock point), `DateTime` (a calendar date and time with a fixed UTC offset), and RFC-3339 formatting and parsing. It does **not** provide `sleep` (prelude, `sleep(d: u64)`, `spec/concurrency.md` §2), time zone databases, locale formatting, `strftime` patterns, leap-second handling, or timers/tickers (a loop of `sleep` and `Instant` suffices; a `Ticker` is L-time-5).

**Consistency with duration literals.** A duration literal such as `250ms` or `5s` has type `u64` and means milliseconds (`spec/language.md` §5, Q112), and the prelude and `std/sync` take timeouts as `u64` milliseconds. `Duration` is a distinct, finer type; the two meet at four named conversions and nowhere implicitly (§6.1):

```
const d = Duration.from_ms(1500ms);           // literal u64 -> Duration, exact for every literal value
sleep(d.as_ms_ceil())?;                       // Duration -> u64 ms for sleep / scope timeout / select timeout
```

**Timeout convention (library-wide; fixed in the consistency pass, `lib/README.md` Conventions).** A library function that bounds a wait takes `timeout_ms: u64` (milliseconds, a parameter named `timeout_ms`; an optional timeout is `Option(u64)` with the same name; `0` means "poll once" for a `_timeout` wait and is `InvalidInput` for a persistent setting). **Three rules (Q173):** (1) a timeout of `0` means poll and never means infinite; (2) no value, `u64::MAX` included, means "forever": waiting without a limit is a separate operation (`recv`/`recv_timeout`, `wait`/`wait_timeout`, `accept`/`accept_timeout`), and an optional setting expresses "none" as `None`; (3) the bridge from a `Duration` is `as_ms_ceil()`, which rounds up and **saturates**, so a very long `Duration` becomes a very long but finite timeout (about 584 million years) and never wraps to a short one. Every module that has timeout parameters refers here. The language-level forms (`sleep`, `scope timeout(d)`, `select ... timeout(d)`, duration literals) are `u64` milliseconds (`language.md` §5, Q112), so one number works everywhere and a literal (`2s`) can be passed directly. `Duration` is never a parameter type of another module's timeout. The only `Duration` consumer outside this module is `std/cli`'s `FromArg(Duration)`, whose result the program converts at the call. Conversions, all named and explicit (E300 if mixed up):

| From | To | Operation | Notes |
|---|---|---|---|
| duration literal / `u64` ms | `Duration` | `Duration.from_ms(ms)` | exact, never fails |
| `Duration` | `u64` ms for a timeout | `d.as_ms_ceil()` | rounds up and saturates: a timeout never fires early |
| `Duration` | `u64` ms for a count | `d.as_ms()` | truncates, saturates |
| `Option(Duration)` | `Option(u64)` | `d.map(as_ms_ceil)` or an explicit `match` | for `set_read_timeout` |

Users of the convention: `sleep`, `scope timeout`, `select timeout` (language); `os.Signals.wait_timeout`, `process.Child.wait_timeout`, `net.TcpListener.accept_timeout`, `net.TcpStream.connect_timeout`, `net.TcpStream.set_read_timeout`/`set_write_timeout`, `net.UdpSocket.set_read_timeout`, and the C binding functions (`uint64_t timeout_ms` with a `has_timeout` flag). Deadlines (an absolute point) are `Instant` values and are not accepted by those APIs; compute `deadline.checked_duration_since(Instant.now())` and convert.

## 3. Import

```
use time = include(std/time.sc);
```

`time.Duration`, `time.Instant`, `time.SystemTime`, `time.DateTime`, `time.TimeErr`, `time.ZERO`, `time.UNIX_EPOCH` and the functions below are in scope under `time`. A name whose capability (`spec/bindings.md` §3: `HAS_CLOCK_MONO`, `HAS_CLOCK_WALL`, `HAS_LOCAL_TZ`) is absent is not declared; using it is E200. `Instant.now` and `SystemTime.now` are binding-backed (family `sc_time_*`): with no OS binding selected, a use is E214 at the call (Q171).

## 4. Types

```
pub struct Duration { secs: u64, nanos: u32 }
pub struct Instant { since: Duration }                    // offset from an unspecified origin
pub struct SystemTime { secs: i64, nanos: u32 }          // offset from 1970-01-01T00:00:00Z
pub struct DateTime { pub year: i32, pub month: u8, pub day: u8, pub hour: u8, pub minute: u8,
                      pub second: u8, pub nanos: u32, pub offset_min: i16 }
pub struct SystemTimeErr { pub gap: Duration }
pub enum TimeErr { Syntax(usize), OutOfRange, InvalidDate }
pub const ZERO: Duration = Duration { secs: 0, nanos: 0 };
pub const MAX: Duration = Duration { secs: 18446744073709551615, nanos: 999999999 };
pub const UNIX_EPOCH: SystemTime = SystemTime { secs: 0, nanos: 0 };
```

- `Duration`: invariant `nanos < 1_000_000_000` (the fields are private, so safe code cannot break it; `time.ZERO` and `MAX` satisfy it). Range: 0 to 2^64 − 1 seconds, which contains every `u64`-millisecond value, so `Duration.from_ms` never fails. `Copy`, `Zeroable` (all-zero is `ZERO`), `Send`, `Sync`, not an owner, not GC-carrying. C layout: `struct { uint64_t secs; uint32_t nanos; }` in that order. `PartialEq`, `Eq`, `PartialOrd`, `Ord` are satisfied in this unit, lexicographically on `(secs, nanos)`, with the `Eq`/`Ord` laws discharged `by test` (`spec/rules.md` B.2); it also satisfies `Hash` of `std/hash`.
- `Instant`: monotonic non-decreasing within a process; origin unspecified and not comparable across processes or to `SystemTime`. `Copy`, `Zeroable` (the origin itself), `Send`, `Sync`, `Ord` as `Duration`, not `Hash`-able across runs. Not GC-carrying. No public conversion to a number.
- `SystemTime`: signed seconds since the Unix epoch plus `nanos < 10^9` counted forward (so `-0.5 s` is `{ secs: -1, nanos: 500_000_000 }`). `Copy`, `Zeroable` (the epoch), `Send`, `Sync`, `Ord` on `(secs, nanos)`. Not monotonic: it may jump backwards.
- `DateTime`: proleptic Gregorian calendar, years -9999..9999 for formatting; field ranges `month 1..=12`, `day 1..=days_in_month`, `hour 0..=23`, `minute 0..=59`, `second 0..=59` (`60` is accepted by `parse_rfc3339` and normalised, §6.5), `offset_min -1439..=1439`. Plain struct, `Copy`, `Zeroable` (all-zero is **invalid** as a date: `validate` rejects it), `Send`, `Sync`. All fields `pub`, so `validate` is the check.
- `SystemTimeErr`, `TimeErr`: plain, `Copy`, satisfy `Error` (§7). Not GC-carrying.

## 5. Requirements

None declared. Satisfactions provided: `PartialEq`, `Eq`, `PartialOrd`, `Ord` for `Duration`, `Instant`, `SystemTime`; `Hash` for `Duration` and `SystemTime`; `Format` (`std/fmt`) for `Duration` (shortest exact form, `1h2m3.5s`), `DateTime` (RFC-3339, nanoseconds trimmed), and `SystemTime` (RFC-3339 UTC); `Error` for `TimeErr` and `SystemTimeErr`; `ErrFrom` is not provided. Operators `+`/`-` are **not** satisfied (`Add(Duration)` would have to wrap or trap on overflow; the named `checked_*` and `sat_*` operations make the choice visible, L-time-2).

## 6. Functions and methods

All functions are total and non-blocking unless stated. **No function in this module is a cancellation point** (`spec/concurrency.md` §4). Nothing allocates (Q171): the formatting operations write into a caller-supplied `Writer`; a `String` is obtained with `String.format(&d)` (the `Format` satisfactions of §7) or by writing into a `String`, which satisfies `Writer`.

### 6.1 `Duration`

```
pub fn Duration.new(secs: u64, nanos: u32) -> Duration or TimeErr;
pub fn Duration.from_secs(s: u64) -> Duration;
pub fn Duration.from_ms(ms: u64) -> Duration;
pub fn Duration.from_us(us: u64) -> Duration;
pub fn Duration.from_ns(ns: u64) -> Duration;
pub fn Duration.from_secs_f64(s: f64) -> Option(Duration);
pub fn Duration.as_secs(self: Duration) -> u64;
pub fn Duration.subsec_nanos(self: Duration) -> u32;
pub fn Duration.as_ms(self: Duration) -> u64;
pub fn Duration.as_ms_ceil(self: Duration) -> u64;
pub fn Duration.as_ns(self: Duration) -> Option(u64);
pub fn Duration.as_secs_f64(self: Duration) -> f64;
pub fn Duration.is_zero(self: Duration) -> bool;
pub fn Duration.checked_add(self: Duration, o: Duration) -> Option(Duration);
pub fn Duration.checked_sub(self: Duration, o: Duration) -> Option(Duration);
pub fn Duration.sat_add(self: Duration, o: Duration) -> Duration;
pub fn Duration.sat_sub(self: Duration, o: Duration) -> Duration;
pub fn Duration.checked_mul(self: Duration, n: u64) -> Option(Duration);
pub fn Duration.checked_div(self: Duration, n: u64) -> Option(Duration);
pub fn Duration.parse(s: str) -> Duration or TimeErr;
pub fn Duration.write(W: type, self: Duration, w: ^W) -> Result(void, IoErr) where Writer(W);   // the text of Format(Duration)
```

- `new` fails with `OutOfRange` if `nanos >= 10^9`. `from_ms(ms)` is `secs = ms / 1000`, `nanos = (ms % 1000) * 10^6`: exact for all `u64`, so every duration literal (`spec/language.md` §5) converts without loss; `from_us`, `from_ns` likewise. `from_secs_f64` is `None` for NaN, negative, or a value above `MAX` and rounds to the nearest nanosecond (ties to even).
- `as_ms` truncates towards zero and **saturates** at 2^64 − 1; `as_ms_ceil` rounds up and saturates; both feed `sleep`, `scope timeout(...)` and `select timeout(...)`, which take `u64` milliseconds. Use `as_ms_ceil` for timeouts so that a timeout never fires early. `as_ns` is `None` above 2^64 − 1 ns (about 584 years). `as_secs_f64` rounds to nearest.
- `checked_*` return `None` on overflow (`checked_sub` when `o > self`, `checked_div` when `n == 0`); `sat_add` clamps to `MAX`, `sat_sub` to `ZERO`. `checked_mul` and `checked_div` are exact to the nanosecond (division truncates).
- `parse` accepts one or more `<digits><unit>` terms with units `h`, `m`, `s`, `ms`, `us`, `ns`, in any order, summed (`"1h30m"`, `"250ms"`, `"1s500ms"`); the same suffixes as duration literals plus `us`/`ns`. No sign, no whitespace, no fraction, no empty input. `Err(Syntax(pos))` names the first bad byte offset; `Err(OutOfRange)` on overflow. `Duration.write` (and `String.format(&d)`) writes the inverse form with the largest units first and zero terms omitted (`"0s"` for zero); the round trip holds through `write`/`format`: `parse(format(d)) == d` for every `d`.
- Complexity: O(1), except `parse` and `Duration.write` O(n).

### 6.2 Clocks

```
pub fn Instant.now() -> Instant;
pub fn Instant.elapsed(self: Instant) -> Duration;
pub fn Instant.duration_since(self: Instant, earlier: Instant) -> Duration;
pub fn Instant.checked_duration_since(self: Instant, earlier: Instant) -> Option(Duration);
pub fn Instant.checked_add(self: Instant, d: Duration) -> Option(Instant);
pub fn Instant.checked_sub(self: Instant, d: Duration) -> Option(Instant);
pub fn SystemTime.now() -> SystemTime;
pub fn wall_resolution() -> Duration;
pub fn cpu_time() -> Option(Duration);
```

- `Instant.now` reads the platform's monotonic clock that does not jump with administrator changes of the wall clock (`CLOCK_MONOTONIC` on Linux, `mach_absolute_time` on macOS, `QueryPerformanceCounter` on Windows; whether the suspended time counts is platform-defined, L-time-4). It needs the binding capability `HAS_CLOCK_MONO`: C99 has no monotonic clock (`clock()` is processor time, `time()` is wall time with whole-second granularity), so on a target without it `Instant` is not declared (E200), by design, so that a duration measurement never silently uses a wall clock that can run backwards.
- `duration_since(earlier)` is `ZERO` if `earlier` is later than `self` (monotonic clocks should not go backwards, but a platform bug must not trap); `checked_duration_since` returns `None` instead. `elapsed` is `Instant.now().duration_since(self)`. `checked_add`/`checked_sub` are `None` on overflow of the underlying `Duration`.
- `SystemTime.now` reads the wall clock (`clock_gettime(CLOCK_REALTIME)`, `GetSystemTimePreciseAsFileTime`). With only C99, `HAS_CLOCK_WALL` is still true through the **core C99 fallback** `time(NULL)`, with whole-second granularity (`nanos == 0`) and an implementation-defined epoch that the binding must translate to 1970 (C99 7.23.1p3 does not fix it); `wall_resolution()` reports `from_secs(1)` in that case and the clock's real resolution otherwise. If `time()` returns `(time_t)-1` the binding reports `UNIX_EPOCH` (and `wall_resolution` is `MAX`), never a trap.
- `cpu_time` is the processor time used by the program (`clock()` divided by `CLOCKS_PER_SEC`, C99 7.23.2.1), `None` when `clock()` returns `(clock_t)-1`. It is the one operation that lowers to core C99 on every hosted target.

### 6.3 `SystemTime`

```
pub fn SystemTime.from_unix(secs: i64, nanos: u32) -> SystemTime or TimeErr;
pub fn SystemTime.unix_secs(self: SystemTime) -> i64;
pub fn SystemTime.unix_ms(self: SystemTime) -> i64;
pub fn SystemTime.duration_since(self: SystemTime, earlier: SystemTime) -> Duration or SystemTimeErr;
pub fn SystemTime.checked_add(self: SystemTime, d: Duration) -> Option(SystemTime);
pub fn SystemTime.checked_sub(self: SystemTime, d: Duration) -> Option(SystemTime);
pub fn SystemTime.to_utc(self: SystemTime) -> DateTime or TimeErr;
pub fn SystemTime.local_offset_min(self: SystemTime) -> Option(i16);
```

- `from_unix` fails with `OutOfRange` when `nanos >= 10^9`. `unix_secs` truncates towards negative infinity; `unix_ms` floors and saturates.
- `duration_since` returns `Err(SystemTimeErr { gap })` when `earlier > self` (the wall clock went backwards), with `gap = earlier - self`; callers decide. The two instants are compared exactly.
- `to_utc` is pure arithmetic (days-from-civil, no OS), with `offset_min == 0`; `OutOfRange` outside years -9999..9999. `local_offset_min` is the local zone's offset **at that instant** in minutes east of UTC, from the OS time zone (`localtime_r`/`localtime_s` in the binding, never the non-thread-safe C99 `localtime`); `None` when unknown. It needs `HAS_LOCAL_TZ`. **`TZ` (Q174):** libc `localtime`/`tzset` read the `TZ` variable from the C environment, not from the `std/os` snapshot. The two agree unless the program changed the C environment through the `unsafe` escape hatch `os.c_setenv`/`os.c_unsetenv` (`os.md`), which the snapshot does not see; a program that sets `TZ` that way must expect `local_offset_min` to follow the C environment.

### 6.4 `DateTime`

```
pub fn DateTime.validate(self: &DateTime) -> void or TimeErr;
pub fn DateTime.to_system_time(self: &DateTime) -> SystemTime or TimeErr;
pub fn DateTime.with_offset(self: &DateTime, offset_min: i16) -> DateTime or TimeErr;
pub fn DateTime.weekday(self: &DateTime) -> u8;
pub fn DateTime.day_of_year(self: &DateTime) -> u16;
pub fn is_leap_year(y: i32) -> bool;
pub fn days_in_month(y: i32, m: u8) -> u8;
```

- `validate` returns `InvalidDate` if any field is out of range (including `day` beyond the month and `offset_min` out of range). `to_system_time` validates then converts, subtracting the offset; `OutOfRange` when the instant is not representable. `with_offset` re-expresses the same instant in another offset (it may change the date). `weekday` is 0 = Monday ... 6 = Sunday (ISO). `days_in_month(y, m)` with `m` not in `1..=12` traps (a `requires(m >= 1 && m <= 12)`, discharged statically when `m` is a constant). `is_leap_year` is the Gregorian rule.

### 6.5 RFC-3339

```
pub fn DateTime.write_rfc3339(W: type, self: &DateTime, w: ^W, digits: u8) -> Result(void, IoErr) where Writer(W);
pub fn DateTime.parse_rfc3339(s: str) -> DateTime or TimeErr;
pub fn SystemTime.write_rfc3339(W: type, self: SystemTime, w: ^W, digits: u8) -> Result(void, IoErr) where Writer(W);
```

- `write_rfc3339` writes `YYYY-MM-DDTHH:MM:SS[.f...]Z` or `...+HH:MM`: `Z` when `offset_min == 0`; `digits` is the number of fractional digits, `0..=9` (a larger value is clamped to 9), truncated not rounded; the `T` is upper case. The receiver must be valid: an invalid `DateTime` traps (`requires` on `validate`), since the output would be malformed. `SystemTime.write_rfc3339` is `to_utc` then the above and traps only if `to_utc` fails (a time outside years -9999..9999). Allocates nothing; a writer failure is returned as the writer's `IoErr`; O(1).
- `parse_rfc3339` accepts exactly the RFC 3339 `date-time` grammar: date `YYYY-MM-DD`, `T` or `t` (a space is **not** accepted), time `HH:MM:SS`, optional fraction of 1 or more digits (digits beyond nine are truncated, not rounded), and `Z`/`z` or `±HH:MM`. A seconds value of `60` (leap second) is accepted and normalised to `59` with the fraction kept (L-time-3). Errors: `Syntax(pos)` with the byte offset of the first violation; `InvalidDate` for an impossible date or an offset beyond ±23:59. parsing the text that `write_rfc3339(d, 9)` writes gives back `d` for every valid `d` (fields equal).

## 7. Errors

`TimeErr` (`Syntax(usize)`, `OutOfRange`, `InvalidDate`) and `SystemTimeErr { gap }` are plain types that satisfy `Error` (`spec/errors.md` §3): `message` returns a `str(static)` per variant (`"invalid time syntax"`, `"time value out of range"`, `"invalid calendar date"`, `"system clock went backwards"`). They are allocation-free and usable in freestanding code. Clock operations do not fail: `Instant.now` and `SystemTime.now` return values (the binding retries on `EINTR` and traps only if the OS has no clock at all, which the capability constants exclude at compile time).

Diagnostics: E200 for `Instant`/`SystemTime`/`local_offset_min` on a target without the clock capability; E300 for passing a `Duration` where `u64` milliseconds is expected, or a literal `5s` where a `Duration` is expected (write `Duration.from_ms(5s)`); E313 for an integer literal that does not fit; E102 for a duration literal that overflows `u64` milliseconds (the lexical rule, `spec/language.md` §5).

## 8. Safety

No `unsafe` in the public API; no `unsafe satisfy` (every type is a plain struct of integers, structurally `Send` and `Sync`). The invariants the safe API relies on: `Duration.nanos < 10^9`, `SystemTime.nanos < 10^9` (private fields; every constructor and arithmetic function re-establishes them, so `Ord` and the `checked_*` functions are total); `DateTime` is a public struct and is therefore **not** trusted: every function that takes one either validates (`to_system_time`) or has the documented trap (`write_rfc3339`). Internally the binding's C functions are called inside `unsafe` wrappers with out-parameters on the stack.

## 9. C lowering and platform

| Operation | Lowering |
|---|---|
| `Duration`, `DateTime`, calendar arithmetic, formatting, parsing | pure C99, no library; 64-bit arithmetic only through `uint64_t`/`int64_t` (`<stdint.h>`) |
| `cpu_time` | C99 `clock()` (`<time.h>`); target capability `c_time` (no stub; E214 at the use when the target file says false, Q172) |
| `SystemTime.now` without a platform clock | C99 `time()` with the epoch translation of §6.2; this is the core-C99 fallback |
| `Instant.now`, `SystemTime.now` with a platform clock, `local_offset_min` | the `sc_time_*` functions of the OS binding (`spec/bindings.md` §3) |

```
int sc_time_mono(uint64_t *secs, uint32_t *nanos);                 // HAS_CLOCK_MONO
int sc_time_wall(int64_t *secs, uint32_t *nanos, uint32_t *res_ns); // HAS_CLOCK_WALL; res 0 = unknown
int sc_time_local_offset(int64_t unix_secs, int *offset_min);       // HAS_LOCAL_TZ
```

Each returns `SC_OK` or `-SC_E_UNSUPPORTED`/`-SC_E_OTHER`; the wrappers translate a failure of `sc_time_mono` into a trap `"no monotonic clock"` (it cannot happen on a binding that defines `SC_HAS_CLOCK_MONO`). Generated code never includes `<time.h>` beyond `time`/`clock` for the two core-C99 operations, and never calls `gmtime`, `localtime`, `mktime` or `strftime` (not thread-safe, locale-dependent, `time_t` of unspecified range). A freestanding target has `HAS_CLOCK_*` false, so `Instant` and `SystemTime` are absent and only the pure part remains (`Duration`, `DateTime`, parsing, formatting). `sleep` and timeouts are not here: their binding is the thread binding (`sc_sleep_ms`, `spec/concurrency.md` §7.4).

## 10. Examples

```
use time = include(std/time.sc);

fn timed(work: ref(() -> void)) -> time.Duration {
    const t0 = time.Instant.now();
    work();
    return t0.elapsed();
}

fn stamp() -> String {
    var s = String.new();                              // String satisfies Writer
    const dt = time.SystemTime.now().to_utc() or else (e) { return String.from_str("1970-01-01T00:00:00Z"); };
    dt.write_rfc3339(^s, 3) or else (e) { };           // "2026-12-05T10:15:30.123Z"
    return s;
}

fn wait_a_bit() -> void or Cancelled {
    const d = time.Duration.parse("1s500ms") or time.ZERO;
    sleep(d.as_ms_ceil())?;                            // prelude sleep takes u64 milliseconds
    sleep(250ms)?;                                     // a literal is already u64 milliseconds
    return Ok();
}
```

## 11. Open questions

- **L-time-1** `Duration` as a struct vs `type Duration = u64` (milliseconds, identical to literals). Struct chosen: nanosecond precision is needed for `Instant`/`SystemTime` arithmetic, and a distinct type stops `u64` byte counts and millisecond counts from being mixed. Cost: one explicit conversion (`from_ms`, `as_ms_ceil`) at calls to `sleep`/`scope timeout`. Alternative: make `sleep`/`select timeout` generic over a `ToMillis` requirement satisfied by `u64` and `Duration` (needs a prelude change; not recommended before v1). **Resolved (Q173):** `timeout_ms: u64` stays; the struct is kept and `Duration.as_ms_ceil()` (rounds up, saturates) is the documented bridge (§2 Timeout convention).
- **L-time-2** **Resolved (group C):** keep the named `checked_*`/`sat_*` functions, no operators. Operators on `Duration` (`+`, `-`, `*`): omitted because wrapping would be wrong and trapping is not what the language's integer model says (wrap). Option: satisfy `Add`/`Sub` with saturating semantics. Recommended: keep the named functions.
- **L-time-3** **Resolved (group C):** normalise leap second `:60` to `:59`. Leap seconds: `parse_rfc3339` normalises `:60` to `:59` (documented loss); alternative is to reject. Recommended: normalise (RFC 3339 requires accepting it).
- **L-time-4** **Resolved (group C):** suspend time is not guaranteed either way. Whether `Instant` counts system suspend (`CLOCK_BOOTTIME`) or not (`CLOCK_MONOTONIC`). Recommended: not guaranteed either way; add `Instant.now_boot()` later if needed.
- **L-time-5** **Deferred (group C):** `Ticker`. `Ticker`/`Timer` helper (periodic deadlines without drift) belongs here or in `std/sync`; deferred.
- **L-time-6** Tier. **Resolved (Q171):** `std/time` is Tier 1 with no file split; `Instant.now` and `SystemTime.now` are binding-backed items (E214 at the use when the OS binding is not selected), `cpu_time` needs the target capability `c_time`, and the allocating `to_rfc3339`/`to_string` became `write_rfc3339`/`Duration.write` over a `Writer`.
- **L-time-7** **Resolved (group C):** no time zone database. Time zone database (`America/New_York`): out of scope; `local_offset_min` is the only zone access. A `std/tz` or `ext/` package is the route.
- **L-time-8** `Format(Duration)`/`Format(DateTime)` text is fixed here but the `Format` requirement is owned by `std/fmt`. Resolved in consistency pass against `fmt.md`: `Format.fmt(self: &T, f: ^Formatter(_)) -> Result(void, FmtErr)`; the satisfactions are written here (place 2: the head types are declared in this unit), `std/fmt` provides none for these types; `Duration.write`/`DateTime.write_rfc3339` write into any `Writer` and `String.format` gives a `String` (Q171). `std/time` therefore depends on `std/fmt` and `std/hash`.
