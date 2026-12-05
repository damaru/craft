# std/io: standard streams, whole-file helpers, `Reader`/`Writer`, `BufReader`/`BufWriter`

- **Date:** 2026-12-05
- **Status:** Specified-anchor for `read_file`, `write_file`, `println`, `eprintln` (variadic macros since Q167); `Reader`/`Writer` and buffering are candidate additions, marked **(new)**.
- **Tier:** 3 (hosted: needs an OS stream layer; the requirements and buffers are pure, L-io-4).
- **Anchor:** `spec/modules-and-tooling.md` §2 (`std/io` row); `spec/stdlib.md` §4; `spec/errors.md` §2, §3; `spec/concurrency.md` §4 (cancellable I/O, blocking foreign calls); `spec/language.md` §13.3, §14.4; `spec/examples/json_rpc.sc`.
- **Depends on:** `std/vec` (`Vec(u8)`), `std/str` (`String`), `std/error` (`Error`), `std/fmt` (`FmtSink`, `FmtErr`, `Format`: the `IoSink` bridge of §4). `std/fs` (`File`), `std/net`, `std/process` implement `Reader`/`Writer` for their types and depend on this module.
- **Replaces:** `<stdio.h>`: `stdin`/`stdout`/`stderr`, `fread`/`fwrite`/`fgets`/`fflush`, `puts`/`fputs`, whole-file `fopen`/`fread`/`fclose` idioms.

## 1. Purpose and scope

Byte streams. `println` and `eprintln` for text, `read_file` and `write_file` for whole files, and the `Reader` and `Writer` requirements that every byte source and sink satisfies, with generic helpers and buffered adapters. Formatting itself (`snprintf` replacement) belongs to `std/fmt`; a `Writer` is a legal destination for it (§4).

Not provided: file handles, metadata, directories (`std/fs`), paths (`std/path`), sockets (`std/net`), processes (`std/process`), terminal control, `printf`-style formatting, text decoding (`std/utf8`), asynchronous I/O. Text is bytes: nothing here checks UTF-8 (`language.md` §4.4).

## 2. Import

```
use io = include(std/io.sc);        // io.println, io.read_file, io.Reader, ...
include(std/io.sc);                  // println, read_file, Reader, Writer, IoErr, ...
```

After import: the functions of §6, `IoErr`, `IoErrKind`, `Reader`, `Writer`, `Stdin`, `Stdout`, `Stderr`, `BufReader`, `BufWriter`, `SliceReader`, `IoSink`, and the satisfactions of §4.

## 3. Types

```
pub enum IoErrKind {                                                          // (new)
    NotFound, PermissionDenied, AlreadyExists, InvalidInput, InvalidData, Interrupted,
    WouldBlock, UnexpectedEof, WriteZero, BrokenPipe, IsDirectory, NotDirectory, Cancelled,
    DirectoryNotEmpty, TimedOut, Unsupported, OutOfMemory,                    // (new) added by the consistency pass:
    AddrInUse, AddrNotAvailable, ConnectionRefused, ConnectionReset,          // produced by std/fs, std/os, std/process, std/net
    Other
}
pub struct IoErr { pub kind: IoErrKind, pub os: c_int }                       // os: errno of the failing C call, 0 if none
pub struct Stdin  { /* private, zero-sized in effect */ }
pub struct Stdout { /* private */ }
pub struct Stderr { /* private */ }
pub struct SliceReader(a: lifetime) { /* private: data: slice(a, u8), pos: usize */ }
pub struct BufReader(R: type) { /* private: inner: R, buf: Vec(u8), pos: usize, end: usize */ }
pub struct BufWriter(W: type) { /* private: inner: Option(W), buf: Vec(u8) */ }
pub struct IoSink(a: lifetime, W: type) { /* private: w: mut(a, W), err: Option(IoErr) */ }   // (new) Writer -> fmt.FmtSink bridge, §4
```

`IoErr` is the type named by the anchor (`Result(Vec(u8), IoErr)`); its fields are a **(new)** refinement. The kinds `DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused` and `ConnectionReset` are produced by the hosted modules (`std/fs`, `std/os`, `std/process`, `std/net`, which return `IoErr` and have no error type of their own); the portable status-code mapping to these kinds is `std/os` §9.2. A kind is a classification only: callers match on the kinds they handle and treat the rest as `Other`; new kinds may be appended in later versions, so an exhaustive `match` without a `default` arm is not recommended. `IoSink(a, W)` is not `Copy`, not `Zeroable`, not an owner (it holds an exclusive borrow), neither `Send` nor `Sync` unless `W` is `Send`, and invariant in `W`.

| Property | `IoErr`, `IoErrKind` | `Stdin`/`Stdout`/`Stderr` | `SliceReader(a)` | `BufReader(R)` | `BufWriter(W)` |
|---|---|---|---|---|---|
| `Copy` / `Zeroable` | yes / yes (zero kind is `NotFound`; the enum is not guaranteed to stay in this order) | yes / yes | yes / no (it holds a slice) | no / no | no / no |
| `Drop` | no | no | no | when `R` needs a drop (inherited from the field; it owns `buf`, so always an owner) | yes: flushes best effort, then drops the inner writer |
| `Send` / `Sync` | yes / yes | yes / yes (the platform stream layer serialises calls, §9) | `Send`/`Sync` as `slice` | `Send` when `R` is; never `Sync` | `Send` when `W` is; never `Sync` |
| GC-carrying | no | no | no | when `R` is | when `W` is |
| Variance | none | none | covariant in `a` | invariant in `R` | invariant in `W` |

`BufReader` and `BufWriter` own their inner stream by value; borrow a stream by wrapping `mut(a, W)` in a user type that satisfies `Writer`/`Reader`, or use the helper functions of §6.3, which take the stream by `mut`.

## 4. Requirements and satisfactions

```
pub requirement Reader(R: type) {                                              // (new)
    fn read(self: mut(R), buf: ^[]u8) -> Result(usize, IoErr);
}
pub requirement Writer(W: type) {                                              // (new)
    fn write(self: mut(W), buf: []u8) -> Result(usize, IoErr);
    fn flush(self: mut(W)) -> Result(void, IoErr);
}
```

**`Reader.read` contract** (no formal laws: the operations have effects, which are outside proofs, `rules.md` C.5): it reads at most `buf.len` bytes into the front of `buf` and returns `Ok(n)` with `0 <= n <= buf.len`. `Ok(0)` with a non-empty `buf` means end of stream; with an empty `buf` it means nothing. An `Err` with kind `Interrupted` means no bytes were read and the call may be retried; any other `Err` leaves the stream in an implementation-defined state and `buf` contents unspecified. It may block. A short read is not an error.

**`Writer.write` contract**: it writes a prefix of `buf` and returns its length `n` (`0 <= n <= buf.len`; `Ok(0)` for a non-empty `buf` is reported by `write_all` as `WriteZero`). `flush` pushes buffered bytes toward the destination and returns when they are accepted; it is a no-op for an unbuffered writer. Both may block.

Satisfactions written by this module (the unit of the requirement, or of the type's head, `rules.md` H.3):

```
satisfy Reader(Stdin)                  { const read = Stdin.read; }
satisfy Writer(Stdout)                 { const write = Stdout.write; const flush = Stdout.flush; }
satisfy Writer(Stderr)                 { ... }                                // unbuffered
satisfy(a: lifetime) Reader(SliceReader(a)) { const read = SliceReader(a).read; }
satisfy(R: type) Reader(BufReader(R)) where Reader(R)  { const read = BufReader(R).read; }
satisfy(W: type) Writer(BufWriter(W)) where Writer(W)  { const write = BufWriter(W).write; const flush = BufWriter(W).flush; }
satisfy Writer(Vec(u8))                { ... }     // appends; never fails except by allocation trap; orphan rule place 1 (the requirement's unit)
satisfy Writer(String)                 { ... }     // appends the bytes
satisfy Error(IoErr)                   { const message = IoErr.message; }
```

`std/fs` writes `Reader(File)`/`Writer(File)`, `std/net` and `std/process` their own: each lies in the unit that declares the type (place 2).

**`std/fmt` sink (resolved in the consistency pass, replaces L-io-1 and L-fmt-3).** `std/fmt` (Tier 1, it may not import this module) owns the freestanding requirement `FmtSink(S)` with the single operation `write_bytes(self: mut(S), b: []u8) -> Result(void, FmtErr)`. A blanket `satisfy(W: type) FmtSink(W) where Writer(W)` is legal only in the unit of the requirement (`rules.md` H.3 place 1; `W` has no head type), i.e. in `std/fmt`, which cannot see `Writer`. So the bridge is one adapter type declared here, whose head type makes the satisfaction legal in this unit (H.3 place 2):

```
pub fn IoSink(a: lifetime, W: type).new(w: mut(a, W)) -> IoSink(a, W) where Writer(W);                // (new)
pub fn IoSink(a: lifetime, W: type).write_bytes(self: mut(IoSink(a, W)), b: []u8) -> Result(void, fmt.FmtErr);
pub fn IoSink(a: lifetime, W: type).take_err(self: mut(IoSink(a, W))) -> Option(IoErr);
satisfy(a: lifetime, W: type) fmt.FmtSink(IoSink(a, W)) where Writer(W) { const write_bytes = IoSink(a, W).write_bytes; }
pub fn write_fmt(T: type, W: type, w: mut(W), v: &T) -> Result(void, IoErr) where Writer(W), fmt.Format(T);   // (new)
```

`IoSink.write_bytes` is `write_all` on the borrowed writer; on `Err(e)` it stores `e` in the adapter and returns `Err(FmtErr.Sink)`; `take_err` returns and clears the stored `IoErr`. `write_fmt` is the convenience that hides the adapter: it builds an `IoSink`, runs `fmt.write`, and turns `FmtErr.Sink` back into the stored `IoErr` (so the caller sees the real I/O error; `FmtErr.Full` cannot occur for a `Writer`). It does not flush. No per-type `FmtSink` satisfactions for `Stdout`, `Stderr`, `BufWriter(W)` or `File` are written: all of them reach `fmt` through `IoSink`. Growable in-memory destinations are not `Writer`-based: `FmtSink(Vec(u8))` and `FmtSink(String)` are written by `std/vec` and `std/str` (place 2), so formatting into memory stays free of this hosted module.

## 5. Semantics shared by all operations

- **Errors.** Fallible operations return `Result(T, IoErr)`; they never trap for an I/O condition. They trap only on allocation failure (operations that grow a `Vec`/`String`), on a violated `requires`, and on misuse that the type system cannot exclude (stated per operation).
- **Cancellation.** The C99 lowering of every operation here calls a blocking C library function, which does not observe the cancellation flag (`concurrency.md` §4, "blocking foreign calls are not cancellable"). **No operation of this module is a cancellation point** in the portable lowering: it does not return `Cancelled` and a `scope timeout(d)` waits for it at the barrier. `IoErrKind.Cancelled` exists for `Reader`/`Writer` implementations that are cancellable (`std/net` sockets, `std/process` pipes, user types): generic code that propagates `IoErr` with `?` then propagates cancellation unchanged. A hosted binding may make `Stdin.read` cancellable (L-io-3).
- **Interruption.** `EINTR` is retried internally by the helper functions of §6.3 and `read_file`/`write_file`; the primitive `read`/`write` of the types may return `Interrupted`.
- **Allocation.** Stated per operation; an allocating operation traps on failure like `box` (`language.md` §11.2).
- **No hidden global state** other than the C stream objects behind `Stdin`/`Stdout`/`Stderr`.

## 6. Functions and methods

### 6.1 Text output (anchor; variadic since Q167)

`print`, `println`, `eprint` and `eprintln` are compile-time functions with a rest parameter (`language.md` §3.1, Q167): they take any number of arguments of any types that satisfy `fmt.Format`, and write them separated by one space. The anchor's `println(s: str)` and `eprintln(s: str)` are the one-argument case and keep their meaning.

```
pub fn @print(args: ...expr) -> stmt;          // (new) args to standard output, separated by ' '
pub fn @println(args: ...expr) -> stmt;        // same, then '\n'
pub fn @eprint(args: ...expr) -> stmt;         // (new) to standard error
pub fn @eprintln(args: ...expr) -> stmt;       // same, then '\n'
pub fn @try_print(args: ...expr) -> expr;      // (new) as print; the expression has type Result(void, IoErr)
pub fn @try_println(args: ...expr) -> expr;    // (new) as println; Result(void, IoErr)
pub fn flush_stdout() -> Result(void, IoErr);  // (new)

// Expansion support, public because expansions name it; not meant to be called directly (new):
pub struct Printer { /* private: stream, first: bool, err: Option(IoErr); holds the stdio lock */ }
pub fn Printer.begin(to_stderr: bool) -> Printer;
pub fn Printer.arg(T: type, self: mut(Printer), v: ref(T)) where fmt.Format(T);
pub fn Printer.end(self: Printer, newline: bool) -> Result(void, IoErr);
fn Printer.release(self: mut(Printer));          // private: unlocks if still held
satisfy Drop(Printer) { const drop = Printer.release; }    // releases the stdio lock
```

```
io.println("this is a number", 42, "with", "any number of", "arguments");
// output: this is a number 42 with any number of arguments
io.print("x =", x, "y =", y);   // no newline
io.println();                   // just "\n"
```

**Expansion.** `io.println(a0, ..., aN)` expands, at the call site, to the statement

```
{
    var p = io.Printer.begin(false);
    p.arg(&(a0));
    ...
    p.arg(&(aN));
    p.end(true) or else (_) { };
}
```

`print` passes `false` to `end`; `eprint`/`eprintln` pass `true` to `begin`; `try_print`/`try_println` expand to the same block as an expression whose tail is `p.end(...)` instead of the `or else` statement. The names `p` and `Printer` written by the expansion are hygienic (Q152): an argument that mentions a caller variable named `p` refers to the caller's `p`. Each argument is spliced with its call-site safety context (Q58), so `io.println(*q)` with a raw pointer `q` still needs `unsafe` at the call.

**Semantics.**
- **Arguments** are evaluated left to right, each just before it is written; each is borrowed (`&(ai)`), never moved, so `io.println(name)` leaves a `String` `name` usable. A non-place argument (`io.println(make_string())`) is a temporary that lives until the end of its `p.arg(...)` statement (Q140).
- **Formatting** is each argument's `fmt.Format` satisfaction with the default `FmtSpec` (`Display`), following the rendering rules of `spec/lib/fmt.md` (§Rendering rules of the provided satisfactions): `str` and `String` as their bytes, without quotes; integers in decimal; `bool` as `true`/`false`; `char` as its UTF-8 encoding. An argument whose type has no `Format` satisfaction is E505 at that argument (the diagnostic names its position in the call). For another layout (hex, width, precision), format into a buffer first with `fmt.format_to_str` and an `FmtSpec`, and pass the resulting `str`.
- **Separator and end:** one space between consecutive arguments, nothing before the first; `println`/`eprintln` then write `'\n'`. With no arguments, `print` writes nothing and `println` writes `'\n'`.
- **Errors:** `print`, `println`, `eprint` and `eprintln` ignore write failures (anchor: they return `void`). After the first failure the remaining arguments are still evaluated but not written. `try_print`/`try_println` return that first failure as `Err(IoErr)`.
- **Atomicity:** `Printer.begin` takes the process-wide stdio lock (`sc_stdio_lock`, `os.md` §9.2), and `Printer.end` (or the drop of the `Printer`) releases it, so the output of one call is never interleaved with another task's `print`. The lock is **recursive** (POSIX `flockfile` semantics), so an argument whose evaluation itself prints does not deadlock; its output appears in the middle of the line. Taking the lock is not a cancellation point.
- **Cost:** no allocation (each argument is formatted straight into the C stream through `IoSink`, §4); O(total output). Not cancellation points.

Standard output keeps the buffering of the C `stdout` object (line-buffered on a terminal, fully buffered otherwise) and is flushed at normal program exit; standard error is unbuffered. A trap does not flush `stdout` (`language.md` §14.4). Bytes are written as given, including embedded NULs; text need not be UTF-8.

**Flushing at exit (Q148).** Nothing in SafeC flushes `stdout` at the end of the program: no SafeC global is dropped (Q143) and there is no exit hook, so the flush is the C runtime's, at normal exit through `main` returning or `exit()`. A user `BufWriter` held in a global is never flushed at exit (its `Drop` never runs); flush it explicitly. `os.exit` must end through C `exit()` so that stdio is flushed (`os.md` §6.3).

### 6.2 Whole files (anchor)

```
pub fn read_file(path: str) -> Result(Vec(u8), IoErr);
pub fn write_file(path: str, data: []u8) -> Result(void, IoErr);
pub fn append_file(path: str, data: []u8) -> Result(void, IoErr);       // (new)
```

- `read_file` opens `path` for reading in binary mode, reads to end of file, closes it, and returns the bytes. It allocates O(file size) (growing geometrically when the size is unknown); traps on allocation failure; returns `Err` for open/read failures (`NotFound`, `PermissionDenied`, `IsDirectory`, ...). The file is closed on every path.
- `write_file` creates or truncates `path` and writes all of `data`, then closes. A partial write is `Err` and leaves the file in an unspecified state; it is not atomic (write a temporary and rename with `std/fs` for that). `append_file` opens for append, creating the file.
- `path` is a `str` holding the platform's path bytes, with no NUL (`InvalidInput` otherwise); `std/path` and `std/fs` offer typed paths. A `str` is not NUL-terminated, so a copy is made for the C call (`CString.from_str`, `std/str`).
- Neither is a cancellation point (§5). Binary mode, no newline translation.

### 6.3 `Reader` and `Writer` helpers (**new**)

```
pub fn read_exact(R: type, r: mut(R), buf: ^[]u8) -> Result(void, IoErr) where Reader(R);
pub fn read_to_end(R: type, r: mut(R), out: mut(Vec(u8))) -> Result(usize, IoErr) where Reader(R);
pub fn write_all(W: type, w: mut(W), buf: []u8) -> Result(void, IoErr) where Writer(W);
pub fn write_str(W: type, w: mut(W), s: str) -> Result(void, IoErr) where Writer(W);
pub fn copy_all(R: type, W: type, r: mut(R), w: mut(W)) -> Result(u64, IoErr) where Reader(R), Writer(W);
```

- `read_exact` fills `buf` completely, retrying short reads and `Interrupted`; end of stream first gives `Err(UnexpectedEof)` (the bytes read so far stay in `buf`).
- `read_to_end` appends everything until end of stream to `out` and returns the count appended; O(n), allocates (geometric growth, traps on failure).
- `write_all` loops `write` until `buf` is written, retrying `Interrupted`; `Ok(0)` from `write` is `Err(WriteZero)`. `write_str` is `write_all` over the bytes of `s`. They do not flush.
- `copy_all` reads with an internal buffer (stack array, no allocation) and writes until end of stream; returns the byte count.
- These helpers are as cancellable as the `Reader`/`Writer` they call: they propagate `Err(Cancelled)` from it.

### 6.4 Standard streams

```
pub fn stdin() -> Stdin;   pub fn stdout() -> Stdout;   pub fn stderr() -> Stderr;
pub fn Stdin.read(self: mut(Stdin), buf: ^[]u8) -> Result(usize, IoErr);
pub fn Stdout.write(self: mut(Stdout), buf: []u8) -> Result(usize, IoErr);
pub fn Stdout.flush(self: mut(Stdout)) -> Result(void, IoErr);
pub fn Stderr.write(self: mut(Stderr), buf: []u8) -> Result(usize, IoErr);
pub fn Stderr.flush(self: mut(Stderr)) -> Result(void, IoErr);
```

(**new**) Handles are zero-sized markers; any number may exist, and they share the C stream state. `Stdin.read` blocks until at least one byte, end of file, or an error; it is not a cancellation point in the portable lowering (§5). `Stdout.write` uses the buffered C stream (the number written is `buf.len` on success); `Stderr.write` is unbuffered.

### 6.5 `SliceReader`, `BufReader`, `BufWriter` (**new**)

```
pub fn SliceReader(a: lifetime).new(data: slice(a, u8)) -> SliceReader(a);
pub fn SliceReader(a: lifetime).read(self: mut(SliceReader(a)), buf: ^[]u8) -> Result(usize, IoErr);   // copies min(buf.len, remaining); O(n)

pub fn BufReader(R: type).new(inner: R) -> BufReader(R) where Reader(R);             // default capacity 8192 bytes
pub fn BufReader(R: type).with_capacity(cap: usize, inner: R) -> BufReader(R) where Reader(R);   // cap == 0 is treated as 1
pub fn BufReader(R: type).read(self: mut(BufReader(R)), buf: ^[]u8) -> Result(usize, IoErr);
pub fn BufReader(R: type).fill_buf(a: lifetime, self: mut(a, BufReader(R))) -> Result(slice(a, u8), IoErr);
pub fn BufReader(R: type).consume(self: mut(BufReader(R)), n: usize) requires(n <= self.buffered());
pub fn BufReader(R: type).buffered(self: ref(BufReader(R))) -> usize;
pub fn BufReader(R: type).read_until(self: mut(BufReader(R)), delim: u8, out: mut(Vec(u8))) -> Result(usize, IoErr);
pub fn BufReader(R: type).read_line(self: mut(BufReader(R)), out: mut(Vec(u8))) -> Result(usize, IoErr);
pub fn BufReader(R: type).into_inner(self: BufReader(R)) -> R;

pub fn BufWriter(W: type).new(inner: W) -> BufWriter(W) where Writer(W);
pub fn BufWriter(W: type).with_capacity(cap: usize, inner: W) -> BufWriter(W) where Writer(W);
pub fn BufWriter(W: type).write(self: mut(BufWriter(W)), buf: []u8) -> Result(usize, IoErr);
pub fn BufWriter(W: type).flush(self: mut(BufWriter(W))) -> Result(void, IoErr);
pub fn BufWriter(W: type).into_inner(self: BufWriter(W)) -> Result(W, IoErr);
```

- `BufReader.fill_buf` returns the buffered bytes, reading from the inner reader only when the buffer is empty (an empty slice means end of stream). The slice borrows the `BufReader`; `consume(n)` marks `n` bytes used and needs `^self`, so it is E001 while the slice is live. `read` copies from the buffer, and when the buffer is empty and `buf` is at least as large as the buffer capacity it reads directly into `buf`.
- `read_until` appends bytes up to and including `delim` (or to end of stream) to `out` and returns the number appended (0 at end of stream). `read_line` is `read_until(10, ...)` (byte value of `\n`); line text is bytes, not validated (`String.from_bytes` in `std/str` makes a `String`). A line longer than memory traps on allocation failure.
- `BufWriter.write` appends to the buffer and flushes to the inner writer when the buffer would overflow; a `buf` at least as large as the capacity is written through. `flush` writes the buffer then flushes the inner writer. Drop flushes ignoring errors (use `into_inner` or `flush` to observe them).
- `into_inner` of a `BufReader` returns the inner reader and **discards** buffered unread bytes; of a `BufWriter` flushes first and returns `Err` if that fails, in which case the inner writer is dropped.
- Allocation: the buffer is one `Vec(u8)` allocated by the constructor (trap on failure); no per-call allocation except `read_until`/`read_line` growing `out`. Complexity O(n) over bytes moved.

### 6.6 Errors from the platform

```
pub fn IoErr.message(a: lifetime, self: ref(a, IoErr)) -> str(a);          // a str(static) per kind
pub fn IoErr.from_errno(e: c_int) -> IoErr;                                 // (new) maps errno values to kinds, os = e
```

`from_errno` is the `std/error` errno mapping applied to I/O kinds (`ENOENT` to `NotFound`, `ENOTEMPTY` to `DirectoryNotEmpty`, `ETIMEDOUT` to `TimedOut`, `ENOMEM` to `OutOfMemory`, `EADDRINUSE` to `AddrInUse`, `ECONNREFUSED` to `ConnectionRefused`, `ECONNRESET` to `ConnectionReset`, and so on); C99 defines only `EDOM`, `ERANGE`, `EILSEQ`, so every other value is platform-defined and unknown values map to `Other`. The hosted modules do not use it: they build `IoErr` from the binding's portable status codes (`std/os` §9.2).

## 7. Errors

- `IoErr` (§3) is the error type of every fallible operation. It satisfies `Error` and is converted at `?` through user `ErrFrom(E, IoErr)` satisfactions (`spec/errors.md` §2.2).
- Diagnostics raised by misuse: E505 (a type used with a helper without `Reader`/`Writer`), E001 (`consume` or any `^reader` operation while a `fill_buf` slice is live), E002 (use of a `BufReader`/`BufWriter` after `into_inner`).
- Traps: allocation failure; failed `requires` of `consume`.

## 8. Safety

- The `unsafe` surface is internal: calls to C stdio (`fopen`, `fread`, `fwrite`, `fclose`, `fflush`) with pointers derived from slices, and `CString` for paths. The public API is safe.
- Invariants: a file opened by `read_file`/`write_file` is closed on every path; `BufReader` keeps `pos <= end <= buf.len`; `BufWriter` keeps `buf.len <= capacity`; a `BufWriter` whose inner writer was taken by `into_inner` is not dropped twice (the field is an `Option`, moved out with `take`).
- No `unsafe satisfy`: the stream handles are `Send`/`Sync` by the structural rule (they hold no pointer); the stdio locking they rely on is the platform's (§9).

## 9. C lowering and platform

- Standard streams are the C99 `stdin`, `stdout`, `stderr` objects (`<stdio.h>`); `println` lowers to `sc_stdio_lock`, one `fmt` write per argument through `IoSink` (`fwrite` of the formatted bytes, `fputc(' ')` between arguments), `fputc('\n')` and `sc_stdio_unlock`; whole files use `fopen(path, "rb"/"wb"/"ab")`, `fread`, `fwrite`, `fclose`. The C99 library does not make stream calls thread-safe; a thread binding (`concurrency.md` §1) over POSIX or C11 does (POSIX `flockfile` semantics), and `single` has no concurrency. Programs that print from several tasks rely on that.
- `errno` after a failing call is mapped by `IoErr.from_errno`; the `errno` accessor binding is a libsafec binding (`language.md` Annex B).
- Not available on freestanding targets: `read_file`, `write_file`, the stream handles and `println` need the hosted tier (`language.md` §0.3). The requirements, `SliceReader`, `BufReader` and `BufWriter` need only an allocator (L-io-4).

## 10. Examples

```
use io = include(std/io.sc);

fn main() -> i32 {
    const raw = io.read_file("config.json") or else (e) {
        io.eprintln("cannot read config.json");
        return 2;
    };
    io.println("read ok");

    var out = BufWriter(Stdout).new(io.stdout());
    io.write_str(^out, "line one\n") or else (e) { return 1; };    // the helper takes the writer by mut borrow
    out.flush() or else (e) { return 1; };
    return 0;
}

fn count_lines(data: []u8) -> usize {
    var r = BufReader.new(SliceReader.new(data));
    var line = Vec(u8).new();
    var n: usize = 0;
    while true {
        line.clear();
        const got = r.read_line(^line) or else (e) { return n; };
        if got == 0 { break; }
        n += 1;
    }
    return n;
}
```

## 11. Open questions

1. **L-io-1: `FmtSink` bridge.** Resolved in consistency pass: `std/fmt` owns `FmtSink` (`write_bytes -> Result(void, FmtErr)`); `std/io` declares `IoSink(a, W)` plus the satisfaction and `write_fmt` (§4). Rejected: a blanket satisfaction in `std/fmt` (needs `Writer`, Tier 3); moving `Writer` to a tier-1 module (possible later, see L-io-4; then `IoSink` would become unnecessary because the blanket satisfaction becomes legal in place 1).
2. **L-io-2: `IoErr` shape.** The anchor names the type only. A `kind` plus errno (this file) versus a plain enum of kinds versus an `ErrObj`-style owned error with message. Recommended: the plain struct (zero allocation, `Copy`, fits freestanding-style code).
3. **L-io-3: cancellation of blocking I/O.** `concurrency.md` §4 lets "libsafec I/O functions that are documented as cancellable" return `Cancelled`, but names none, and a portable C99 lowering cannot interrupt `fread`. Options: none cancellable (this file); `Stdin.read` and pipe reads cancellable through a binding that polls the descriptor and the cancel flag; every `Reader`/`Writer` call checks the flag before blocking (does not help a read already blocked).
4. **L-io-4: tier of `Reader`/`Writer`.** The requirements, `BufReader`, `BufWriter`, `SliceReader` have no OS dependence but live in a tier-3 module. Options: keep (this file); split a tier-2 `std/io` core from a tier-3 hosted part; recommended only if embedded users need them.
5. **L-io-5: `println` failure.** **Resolved (Q167):** `print`/`println` keep the anchor's ignore-failure behaviour; the variadic `try_print`/`try_println` return the first `IoErr`.
6. **L-io-6: `read_file(path: str)` versus `Path`.** Without overloading, `std/path`/`std/fs` need their own names (`fs.read(path: Path)`). No change here.
7. **L-io-7: text input.** `read_line` yields bytes into a `Vec(u8)`; a `String` variant (`read_line_string`) and UTF-8 validation belong to `std/str`/`std/utf8`. Recommended: add a `lines()` iterator over `BufReader` once `String` is final.
