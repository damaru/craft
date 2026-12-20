# std/log: levelled, structured logging

Date: 2026-12-05
Status: Candidate (the module file is the full proposal until approved)
Tier: 2 (it allocates: records and formats use `String`/`Vec`; Q171, L-log-6). The stderr default sink is **binding-backed** (OS family `sc_os_*` stdio lock, capability `c_stdio`); importing the module is never E214. The record, filter and formatting parts are pure; the global logger needs `std/atomic` and `std/sync` (any thread binding, including `single`); the default sink needs the C standard error stream. A custom `Sink` makes the module usable on a freestanding target with an allocator (L-log-6)
Anchor: `spec/language.md` §6.4 (a top-level `const` shares state only through `Sync` interior mutability; an owner global is allowed and never dropped, Q143) and `spec/concurrency.md` §4, §5 (cancellation, `Mutex`, `Atomic`) are normative for the constraints this design lives under
Depends on: `std/meta` (`Location`, Q153), `std/str` (`String`), `std/vec` (`Vec`), `std/atomic` (`Atomic`, Q170), `std/sync` (`Mutex`), `std/time` (`SystemTime`, RFC-3339), `std/fmt` (float formatting), `std/rw` (`Writer`), `std/os` (binding stream lock, §9.2 of `os.md`), `std/error`
Replaces: nothing in C99 (the ad-hoc `fprintf(stderr, ...)` and `syslog`-style macros programs write themselves)

## 2. Purpose and scope

`std/log` is a small logging facility: five levels, key-value fields, per-target filtering, pluggable sinks, one process-wide logger, two line formats (human text and one-line JSON). It is for diagnostics of the program itself, not an audit trail: records are best-effort and never make the logging call return an error.

Design constraints this file answers: (1) a plain function is not variadic and cannot see its caller (Q153), so the plain call API takes a message string, a slice of fields and an explicit `Location`, and the `comptime fn` front-ends (`log.info(...)`, L-log-1, Q167) fill the position; (2) a global may hold an owner (never dropped, Q143) but no non-`Sync` state (`language.md` §6.4), so the once-only global logger is installed behind a `Sync` guard, for example a global `Mutex(Option(own(Logger)))` or an `unsafe`-internal pointer published through an atomic; (3) logging must work **while a task is being cancelled** (a cancelled task logs its cleanup), so no logging call is a cancellation point (§6.7).

Not in scope: log rotation, syslog/journald/Windows event log sinks, asynchronous (queued) logging, sampling, per-thread context propagation, `trace`-style spans.

## 3. Import

```
use log = include(std/log.sc);
```

In scope under `log`: `Level`, `Field`, `Value`, `Record`, `Sink`, `Logger`, `Filter`, `Target`, `LineFormat`, `StderrSink`, `WriterSink`, `NullSink`, `LogErr`, and the functions of §6.

## 4. Types

```
pragma(non_exhaustive)
pub enum Level { Error, Warn, Info, Debug, Trace }
pub enum LineFormat { Text, Json }
pub enum Value(a: lifetime) { Str(str(a)), I64(i64), U64(u64), F64(f64), Bool(bool) }
pub struct Field(a: lifetime) { pub key: str(a), pub val: Value(a) }
pub struct Record(a: lifetime) { pub level: Level, pub target: str(a), pub msg: str(a),
                                 pub fields: slice(a, Field(a)), pub time: SystemTime,
                                 pub file: Option(str(static)), pub line: u32 }
pub struct Target { name: str(static) }
pub struct Filter { dflt: Option(Level), rules: Vec(Rule) }
struct Rule { prefix: String, level: Option(Level) }                                // private
pub struct Logger { filter: Filter, sink: dyn_own(Sink + Send + Sync) }
pub struct StderrSink { fmt: LineFormat }
pub struct WriterSink(W: type) { w: Mutex(W), fmt: LineFormat }
pub struct NullSink { }
pub enum LogErr { Syntax(usize), UnknownLevel(usize) }
```

- `Level`: plain enum, `Copy`, `Zeroable` (`Error`), `Send`, `Sync`, `PartialEq`/`Eq` by the plain-enum rule and `PartialOrd`/`Ord` satisfied here in declaration order (**verbosity order**: `Error < Warn < Info < Debug < Trace`). A level `l` is enabled by a maximum `m` when `l <= m`; "off" is `None` in an `Option(Level)`. `Level` is declared `pragma(non_exhaustive)` (Q173): outside this unit a `match` on it needs a `default` arm (E322), and a level is only appended after `Trace` (`lib/README.md` Conventions).
- `Value`, `Field`, `Record`: views over caller data for one call; `Copy`, `Send`, `Sync`, not owners, not `Zeroable` (they hold `str`/`slice`), not GC-carrying. A `Record` is created by `emit` and lives only for the call: a `Sink` must not keep it, because it borrows the message and field storage of the caller (E017).
- `Target`: a `str(static)` name, `Copy`, `Send`, `Sync`; all fields static, so `const NET: log.Target = log.target("net.http");` is a legal top-level constant (§6.2).
- `Filter`, `Logger`: owners (`Drop` through `Vec`, `String`, `dyn_own`); not `Copy`; `Send` and `Sync` (a `Logger` is shared by `ref` between tasks: `Sink` objects are required `Send + Sync`, `Filter` is read-only after construction). Not GC-carrying. `Logger` lowers to a C struct of the `Filter` (vector + level) and the `dyn_own` pair (`void *`, vtable pointer).
- `StderrSink`: plain, `Copy`, `Send`, `Sync`; `WriterSink(W)`: an owner that owns the writer; `Send` and `Sync` when `W: Send`, because all access goes through the `Mutex`; `NullSink`: empty, `Copy`. `LogErr`: plain `Copy` enum satisfying `Error`.
- None is C-ABI-compatible by value.

## 5. Requirements

```
pub requirement Sink(T: type) {
    fn write(self: ref(T), r: ref(Record(_))) -> bool;
    fn flush(self: ref(T)) -> bool;
}
```

`write` consumes one record (one line) and returns `false` if it could not be written; `flush` pushes buffered output and returns `false` on failure. Both take `ref(T)`: a sink is shared by every task that logs, so it synchronises internally (`Mutex`, atomics). `T` appears only as the receiver, so `Sink` is **object-safe** (`spec/generics.md` §5) and `dyn_own(Sink + Send + Sync)` is the type of the installed sink. Laws: none. Obligations the compiler cannot check: `write` and `flush` **must not trap**, must not call any `log` function (re-entry would deadlock a sink that locks, L-log-3), and must not block unboundedly.

Satisfactions provided here: `Sink(StderrSink)`, `Sink(NullSink)`, `satisfy(W: type) Sink(WriterSink(W)) where Writer(W), Send(W)`, `Ord(Level)`, `Format(Level)` (the lowercase name), `Error(LogErr)`.

## 6. Functions and methods

### 6.1 Levels, fields, records

```
pub fn Level.name(self: Level) -> str(static);
pub fn Level.parse(s: str) -> Option(Level);
pub fn kv_str(a: lifetime, key: str(a), v: str(a)) -> Field(a);
pub fn kv_i64(a: lifetime, key: str(a), v: i64) -> Field(a);
pub fn kv_u64(a: lifetime, key: str(a), v: u64) -> Field(a);
pub fn kv_f64(a: lifetime, key: str(a), v: f64) -> Field(a);
pub fn kv_bool(a: lifetime, key: str(a), v: bool) -> Field(a);
pub fn format_text(r: ref(Record(_)), out: ^String);
pub fn format_json(r: ref(Record(_)), out: ^String);
```

- `name` is `"error"`, `"warn"`, `"info"`, `"debug"`, `"trace"`; `parse` is the inverse, ASCII case-insensitive, also accepting `"warning"`; `None` otherwise.
- `kv_*` build fields without allocating. A field key should be an identifier-like ASCII word; this is not checked (a key is escaped by the formatters, below).
- `format_text` and `format_json` append one **complete line including the final `\n`** to `out`; they are what the built-in sinks call, and they are public so a custom sink (or a test) can reuse the exact formats. Text format, fields separated by one space:

  `2026-12-05T10:15:30.123Z INFO  net.http: accepted peer="10.0.0.1:5000" fd=7`

  = RFC-3339 UTC with millisecond precision (`SystemTime.write_rfc3339` with 3 digits), the level name in upper case padded to five columns, the target followed by `:` (omitted with its space when empty), the message, then ` key=value` per field, then ` at=file:line` when `file` is `Some`. A string value is quoted with `"` when it is empty or contains a space, `=`, `"`, `\` or a control byte, with `\"`, `\\`, `\n`, `\r`, `\t` and `\xHH` escapes; invalid UTF-8 bytes are written `\xHH`; other bytes pass through. The message gets the same escapes for control bytes (so a record is exactly one line) but is never quoted. `F64` uses the shortest round-trip decimal form (`std/fmt`), `NaN` and `inf`/`-inf` as those words. JSON format is one object on one line: `{"ts":"...","level":"info","target":"net.http","msg":"accepted","fields":{"peer":"10.0.0.1:5000","fd":7},"at":"file:line"}` where `at` is present only when `file` is `Some`; `fields` is always present (`{}` when empty), keys appear in call order and duplicates are kept; strings escape `"` `\` `\b` `\f` `\n` `\r` `\t` and other controls as `\u00XX`, invalid UTF-8 bytes as `\ufffd`; non-finite floats are `null`. Both are O(size of record) and allocate only by growing `out`.

### 6.2 Targets and the call API

```
pub fn target(name: str(static)) -> Target;
pub fn emit(level: Level, target: str, msg: str, fields: []Field(_)) -> void;
pub fn emit_at(level: Level, target: str, msg: str, fields: []Field(_), at: Location) -> void;   // Location from std/meta (Q153)
pub comptime fn err(msg: expr) -> stmt;     pub comptime fn warn(msg: expr) -> stmt;   pub comptime fn info(msg: expr) -> stmt;      // (new, Q153, Q167) `err` (not `error`, which is a prelude name)
pub comptime fn debug(msg: expr) -> stmt;   pub comptime fn trace(msg: expr) -> stmt;
pub comptime fn error_kv(msg: expr, fields: expr) -> stmt;          // likewise warn_kv, info_kv, debug_kv, trace_kv; `fields` is a []Field(_)
pub fn Target.error(self: Target, msg: str) -> void;        // likewise warn, info, debug, trace
pub fn Target.error_kv(self: Target, msg: str, fields: []Field(_)) -> void;   // likewise the other four
pub fn enabled(level: Level, target: str) -> bool;
```

- `emit` sends one record to the **global logger** (§6.4): it first checks `enabled`, so a disabled level costs one atomic load and a comparison and builds nothing. The `str` arguments are borrowed only for the call; timestamps are taken inside (`SystemTime.now()` where `HAS_CLOCK_WALL`, else `UNIX_EPOCH`). `emit_at` additionally records the source position. The module-level `error`..`trace` and `*_kv` names are the `comptime fn` front-ends of L-log-1 (a plain function cannot see its caller, so there is no plain function of the same name): `log.info(m)` expands, at the call site, to `if enabled(Level.Info, "") { emit_at(Level.Info, "", m, [], Location { file: file(), line: line(), col: meta.column() }); }`, so the message expression is not evaluated for a disabled level; the `Target` methods use the target name; `_kv` variants take fields. There is no formatting inside the module: build a message with `std/fmt` or `String` before the call. The front-ends evaluate the message only when the level is enabled; the plain `emit`, `emit_at` and `Target` methods take an already evaluated `str`, so guard an expensive message with `if log.enabled(...)` there (L-log-1).
- `enabled(level, target)` is the cheap pre-check: a quick comparison against the global maximum level, then, if that passes, the logger's `Filter` for the target.
- A call returns nothing and has no error path: a sink failure increments `log.dropped()` and the record is lost; out-of-memory in the line buffer does not trap in `emit`: the record is dropped and counted in `log.dropped()` (group C, L-log-9), since a diagnostic facility must not take the process down.

### 6.3 Filtering

```
pub fn Filter.new(dflt: Option(Level)) -> Filter;
pub fn Filter.rule(self: ^Filter, prefix: str, level: Option(Level)) -> void;
pub fn Filter.parse(spec: str) -> Filter or LogErr;
pub fn Filter.allows(self: &Filter, target: str, level: Level) -> bool;
pub fn Filter.max_level(self: &Filter) -> Option(Level);
```

`Filter` holds a default level and rules `prefix -> level`; a rule matches a target equal to its prefix or beginning with it followed by `.` (`"net"` matches `net` and `net.http`, not `network`); the **longest matching prefix** wins, the default applies otherwise. `Filter.new(Some(Level.Warn))` is the usual start; `None` is "off". `parse` reads a comma-separated spec of `[target=]level` entries, `level` being a name of §6.1 or `off`; a bare level sets the default; the default is `Error` if the spec has none; whitespace around entries is ignored; e.g. `"warn,net=debug,net.http=off"`. `Err(Syntax(pos))` gives the byte offset of the first violation, `UnknownLevel(pos)` the offset of a bad level word. `max_level` is the most verbose level any rule or the default enables. `rule` allocates; `allows` is O(rules x prefix length), allocation-free.

### 6.4 The global logger

```
pub fn init(logger: Logger) -> void or Logger;
pub fn set_max_level(l: Option(Level)) -> void;
pub fn max_level() -> Option(Level);
pub fn flush() -> bool;
pub fn dropped() -> u64;
pub fn Logger.new(filter: Filter, sink: dyn_own(Sink + Send + Sync)) -> Logger;
pub fn Logger.emit(self: &Logger, level: Level, at: Location, target: str, msg: str, fields: []Field(_)) -> void;   // Location from std/meta (Q153, A18)
```

- `init` installs the process-wide logger **once**: it moves the `Logger` into a heap object that lives for the rest of the program (a global owner is never dropped, Q143), publishes it with a release store, sets the global maximum level to `logger.filter.max_level()`, and registers a C99 `atexit` hook that calls `flush` (so output buffered in a `WriterSink` is written on a normal return from `main` or `os.exit`, not after a trap or `abort`). A second call returns `Err(logger)` handing the argument back; nothing changes. The logger is never freed and stays reachable, so leak checks that treat reachable memory as live do not report it. No leak is required by the language: Q143 allows owner globals (never dropped), and a once-only install may equally use a global `Mutex(Option(own(Logger)))`; the module keeps it behind a private `ptr` in an `unsafe` global with atomics (§8).
- **Before `init`** the logger is a built-in default: `StderrSink` with `LineFormat.Text` and a filter that allows `Warn` and `Error` only, so that errors are never silently discarded by a program that forgot to configure logging (L-log-4).
- `set_max_level(l)` changes the quick-reject level (an `Atomic(u8)`, relaxed); it can only narrow or widen within what the filter allows, it never enables a record the filter rejects. `max_level` reads it. `flush` calls the installed sink's `flush` (and the default's) and returns whether it succeeded; `dropped` is the count of records whose `write` returned `false`.
- `Logger.new` and `Logger.emit` give a **local** logger without touching global state (libraries and tests); `emit` there applies that logger's filter and sink, ignoring the global maximum level. `Logger.emit` takes the source position `at: Location` (`std/meta`) right after `level`, as `meta.md` and A18 state; a caller without a position passes `Location { file: "", line: 0, col: 0 }`, which the formats print as no position. The module-level `emit` forwards to the global logger with that empty location, and `emit_at` forwards its `at`; the `comptime fn` front-ends build the `Location` at the call site and call `emit_at` (or `Logger.emit` for a local logger).
- `Logger` is on the closed interior-mutability list (`language.md` §7.2, Q162): `emit` writes through `self: &Logger`, so a `Logger` place is never read in a contract, fact or proof (E513, E503) and never a C `const`-defined object.

### 6.5 Built-in sinks

```
pub fn StderrSink.new(fmt: LineFormat) -> StderrSink;
pub fn WriterSink(W: type).new(w: W, fmt: LineFormat) -> WriterSink(W) where Writer(W), Send(W);
pub fn WriterSink(W: type).into_inner(self: WriterSink(W)) -> W;
pub fn NullSink.new() -> NullSink;
```

- `StderrSink.write` formats the record into one buffer and issues **one** `fwrite` of the whole line to the C standard error stream and returns `false` if it fails. Because a line is written by one call, lines of different tasks do not interleave within a line on any platform whose `fwrite` is atomic for stdio streams (POSIX locks the stream; C99 does not say, so the binding wraps the call in the process-wide stream lock, §9). No buffering, so `flush` is `true` immediately.
- `WriterSink(W)` formats the record, takes the sink's mutex, calls `W.write` in a loop until the whole line is written (the `Writer` operation of `std/rw`), and releases; `flush` calls `W.flush` under the lock. The mutex acquisition **ignores cancellation** (§6.7). `into_inner` returns the writer (use after `flush`).
- `NullSink` accepts and discards (`write` returns `true`).

### 6.6 Complexity and allocation

An enabled record: one `String` allocation for the formatted line (reused for the call only; freed before return), O(record size) formatting, one sink call. A disabled record: no allocation. `init`, `Filter.rule`, `Logger.new` allocate once. Out-of-memory while growing the line buffer does not trap: as in §6.2, `emit` drops the record and counts it in `log.dropped()` (L-log-9).

### 6.7 Cancellation

No function of this module is a cancellation point (`spec/concurrency.md` §4): a task being cancelled still logs. That requires the sink's mutex to be acquired by an operation that **ignores the cancellation flag**, which `std/sync` does not offer (`Mutex.lock` returns `Err(Cancelled)` at once in a cancelled task, so a `WriterSink` built on it would silently lose every record logged during cleanup). This file therefore uses `Mutex(T: type).lock_nc(a: lifetime, self: ref(a, Mutex(T))) -> MutexGuard(a, T)` (blocking, non-cancellable, ending in bounded time as long as no holder blocks on a cancellable wait), which `std/sync` now declares as **(new)** (`sync.md` §6.1, same name and signature) over the binding function `int sc_mutex_lock_nc(sc_mutex_t *)` (L-log-2, resolved by Q144: `concurrency.md` §5.1 and §7.4 define it, L-sync-9). A `WriterSink` takes its mutex with `lock_nc`, holds it only across the `W.write`/`W.flush` of one line, and a `Writer` that blocks on a cancellable wait (a socket in a cancelled task) must not be wrapped in a `WriterSink` (its `write` would return `Err(Cancelled)`, which `write` reports as `false`, counted in `dropped()`). `StderrSink` needs no mutex (one `fwrite`).

## 7. Errors

`LogErr` is the only error type (`Syntax(usize)`, `UnknownLevel(usize)`), returned by `Filter.parse`; it satisfies `Error` with `str(static)` messages. Logging calls have no error result by design. Diagnostics: E505 for `WriterSink(W)` with a `W` that does not satisfy `Writer` or `Send`; E304 for installing a `dyn_own(Sink)` that was not written with `+ Send + Sync` (the coercion needs the bound, `spec/generics.md` §5); E017 for a `Sink` implementation that stores the `ref(Record(_))`; E401 for any attempt by user code to keep logger state in a `var` global (use `init`); E013 for `gc(Logger)` (owner inside).

## 8. Safety

The public API is safe. **Internal `unsafe`:** the once-only global logger, never dropped (a module-private `var LOGGER: ptr(Logger)` guarded by a `const STATE: Atomic(u8)` with the transitions `0 uninitialised -> 1 initialising -> 2 ready`, release/acquire ordering, accessed only inside `unsafe` blocks, `spec/language.md` §6.4) and the `atexit` registration. Invariants relied on: the pointer is written exactly once before `STATE` becomes 2; it is never freed (so every `ref(Logger)` derived from it is valid for `static`); `Logger` is `Sync` because `Sink` implementations are required `Send + Sync` and `Filter` is never mutated after `init`; `dropped` and `MAX_LEVEL` are atomics. `unsafe satisfy`: none for library types (all structural). A user `Sink` is safe code; its obligations in §5 are about liveness (no re-entry), not memory.

## 9. C lowering and platform

Pure SafeC over `std/atomic`, `std/sync`, `std/time`, `std/fmt` and `std/str`; the only binding-backed part is the stderr default sink (below). Atomics and `Mutex` use the thread binding of `spec/concurrency.md` §7 (the `single` binding suffices for a single-threaded program). The default sink lowers to C99 `fwrite(line, 1, n, stderr)` (`<stdio.h>`); where the thread binding is not `single` the call is bracketed by the binding's stream lock (`sc_stdio_lock`/`sc_stdio_unlock`, declared in the OS binding of `std/os` §9.2 (stream-lock row, added by the consistency pass), since C99 has no stream locks) so a multi-line interleaving cannot split a line. `atexit` is C99 (`<stdlib.h>`). Timestamps need `HAS_CLOCK_WALL` (C99 `time()` fallback gives whole seconds, `.000` in the text format); without any clock the time is the epoch. On a freestanding target without `stderr` (capability `c_stdio` or the OS binding not selected), `StderrSink` stays declared but any use of it is E214 at the use (`spec/bindings.md` §1.4, §1.5), not E200; the default logger is `NullSink` until `init` installs a custom sink; the rest of the module works.

## 10. Examples

```
use log = include(std/log.sc);
use os = include(std/os.sc);

const NET: log.Target = log.target("net.http");

fn handle(peer: str, bytes: u64) -> void {
    const f: [2]log.Field(_) = [log.kv_str("peer", peer), log.kv_u64("bytes", bytes)];
    NET.info_kv("request", f[..]);
    if bytes > 1000000 {
        NET.warn("large request");
    }
}

fn main() -> i32 {
    const filter = log.Filter.parse("warn,net=debug") or else (e) { return 2; };
    const sink: dyn_own(log.Sink + Send + Sync) = box(log.StderrSink.new(log.LineFormat.Text));
    log.init(log.Logger.new(filter, sink)) or else (l) { return 2; };
    handle("10.0.0.1:5000", 42);
    return 0;
}
```

A sink to a file, buffered, JSON:

```
use fs = include(std/fs.sc);
use io = include(std/io.sc);

fn file_sink(path: str) -> dyn_own(log.Sink + Send + Sync) or IoErr {
    const f = fs.File.create(path)?;
    return Ok(box(log.WriterSink(io.BufWriter(fs.File)).new(io.BufWriter.new(f), log.LineFormat.Json)));
}
```

## 11. Open questions

- **L-log-1** Ergonomics without macros. **Resolved (Q153):** a plain function cannot see its caller, so the library takes an explicit `at: Location` (`emit_at`), and `comptime fn` front-ends (`log.info(...)` and the other levels) fill it from `file()`, `line()` and `meta.column()` at the call site (the position of the outermost call in run-time code of the expansion, `language.md` §3.5) and test `enabled` before evaluating the message; `Location` is declared once in `std/meta`; the plain functions stay.
- **L-log-2** Non-cancellable lock. **Resolved (Q144):** `Mutex.lock_nc` is declared in `std/sync` with the binding operation `sc_mutex_lock_nc`, part of `sc_thread_abi_1` (`sync.md` §6.1, L-sync-9; `concurrency.md` §5.1, §7.4).
- **L-log-3** **Resolved (group C):** re-entrancy is documented, not prevented. Re-entrancy: a sink or its `Writer` calling `log.*` deadlocks `WriterSink`. Options: document only (this file), or a task-local re-entrancy flag in the binding (needs thread-local storage, absent from the language). Recommended: document only.
- **L-log-4** **Resolved (group C):** before `init`, `Warn` and above go to standard error. Pre-`init` behaviour: default `Warn`-and-above to standard error (this file) vs silent. Recommended: stderr, because silent failure of the error channel is the worse default.
- **L-log-5** **Resolved (group C):** the global logger is once-only in v1; tests use local `Logger`s. The leaked global (`init` once, no replace, no shutdown) vs a replaceable logger behind an `RwLock`. Replaceable needs reference counting for in-flight records (`Arc(Logger)`), costing an atomic increment per call. Recommended: once-only for v1; tests use local `Logger`s.
- **L-log-6** Tier. **Resolved (Q171):** one file, Tier 2 (records, filters and formats allocate); only the stderr default sink is binding-backed, and a custom `Sink` works on any target (a use of the stderr default without the OS binding or `c_stdio` is E214 at the use).
- **L-log-7** **Deferred (group C):** `Format`-based structured values; `Value` stays a closed set. `Format` of `std/fmt` for structured values (`Format(T)` to build `Field`s from any `T`) is not used here (`Value` is a closed set); an open `Value.Dyn(dyn_ref(a, Format))` variant would allow it. Deferred until `fmt.md` fixes the `Format` shape.
- **L-log-9** **Resolved (group C):** drop-and-count on out-of-memory in `emit`, no trap. Out-of-memory in the logger: trap (this file, consistent with the rest of the library) vs drop-and-count. Recommended: drop-and-count for `emit`, since a diagnostic facility should not be the thing that takes the process down.
- **L-log-8** **Resolved (group C):** timestamp at `emit`; `mono_ns` only if needed later. Timestamps taken at `emit` (not at sink write) so queued sinks keep call order; monotonic time (`Instant`) is not included in the record. Recommended: add `mono_ns: u64` later if needed for ordering across clocks.
