# std/rw: `Reader`, `Writer`, `IoErr`, `SliceReader`, `SliceWriter`

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification). `IoErr` is the error type that the anchors of `std/io` name; it moved here from `io.md` (Q171)
Tier: 1 (no allocator, no OS)
Anchor: `spec/errors.md` §2, §3 (`?`, `Error`); `spec/bindings.md` §3.2 (the C status codes that `IoErr.from_status` maps); `spec/concurrency.md` §4 (cancellable `Reader`/`Writer` implementations)
Depends on: `std/error` (`Error`)
Replaces: the byte-stream part of `<stdio.h>` (`fread`/`fwrite` as an abstraction, not the C streams)

## Purpose and scope

The vocabulary of byte streams, with no operating system and no allocator: the `Reader` and `Writer` requirements, the one I/O error type `IoErr` with its kinds, in-memory readers and writers over caller buffers, and the generic helpers that need no allocation. Everything that moves bytes (`std/io`, `std/fs`, `std/net`, `std/process`, `std/fmt`, `String`, `Vec(u8)`) satisfies or uses these names, so a freestanding program can format into a buffer, parse from a buffer, and propagate I/O errors with `?` without importing any hosted module (Q171).

Not here: standard streams, whole-file helpers and buffering (`std/io`, Tier 2: `BufReader`/`BufWriter` own a `Vec(u8)`), files (`std/fs`), sockets (`std/net`), formatting (`std/fmt`, which formats into any `Writer`).

## Import

```
use rw = include(std/rw.sc);        // rw.Reader, rw.Writer, rw.IoErr, ...
include(std/rw.sc);                  // Reader, Writer, IoErr, SliceReader, SliceWriter, ...
```

After import: the types and requirements of §Types and §Requirements, the functions of §Functions and methods, and the satisfactions below. `std/io` does not re-export these names; a unit that uses `IoErr` and `Reader`/`Writer` with `std/io` includes both.

## Types

```
pragma(non_exhaustive)
pub enum IoErrKind {
    NotFound, PermissionDenied, AlreadyExists, InvalidInput, InvalidData, Interrupted,
    WouldBlock, UnexpectedEof, WriteZero, BrokenPipe, IsDirectory, NotDirectory, Cancelled,
    DirectoryNotEmpty, TimedOut, Unsupported, OutOfMemory,
    AddrInUse, AddrNotAvailable, ConnectionRefused, ConnectionReset,
    Other
}
pub struct IoErr { pub kind: IoErrKind, pub os: i32 }                          // os: platform code of the failing call (its 32-bit pattern), 0 if none
pub struct SliceReader(a: lifetime) { /* private: data: slice(a, u8), pos: usize */ }
pub struct SliceWriter(a: lifetime) { /* private: buf: slice_mut(a, u8), len: usize */ }
```

- `IoErr` and `IoErrKind` (moved from `io.md` §3, Q171). `IoErr` is `Copy`, `Zeroable` (zero kind is `NotFound`, which the append-only policy keeps), `Send`, `Sync`, not an owner. A kind is a classification only: callers match on the kinds they handle and treat the rest as `Other`; new kinds may be appended in later versions, so `IoErrKind` is declared `pragma(non_exhaustive)` (`language.md` §3.1, Q173): outside this unit a `match` on it needs a `default` arm (E322), and constructing kinds and `==` are unaffected. **`os` (Q173)** holds the platform code's 32-bit pattern, not a classification: the POSIX `errno` value, or on Windows the `GetLastError` `DWORD` or `HRESULT` stored in an `i32`, so `err.os as u32` recovers the Windows code. The kinds `DirectoryNotEmpty`, `TimedOut`, `Unsupported`, `OutOfMemory`, `AddrInUse`, `AddrNotAvailable`, `ConnectionRefused` and `ConnectionReset` are produced by the hosted modules (`std/fs`, `std/os`, `std/process`, `std/net`, which return `IoErr` and have no error type of their own).
- `SliceReader(a)`: reads from a caller buffer. `Copy`, not `Zeroable` (it holds a slice), `Send`/`Sync` as `slice`, covariant in `a`, not an owner, no drop.
- `SliceWriter(a)` (was `fmt.SliceSink`, Q171): writes into a caller buffer: `buf` is the destination, `len` the bytes written so far (`len <= buf.len`). Not `Copy` (an exclusive view), not `Zeroable`, `Send` and `Sync` as an exclusive view of `u8`, covariant in `a`, not an owner, no drop. A full buffer is an `IoErrKind` (`WriteZero`), never silent truncation.

## Requirements

```
pub requirement Reader(R: type) {
    fn read(self: mut(R), buf: ^[]u8) -> Result(usize, IoErr);
}
pub requirement Writer(W: type) {
    fn write(self: mut(W), buf: []u8) -> Result(usize, IoErr);
    fn flush(self: mut(W)) -> Result(void, IoErr);
}
```

**`Reader.read` contract** (no formal laws: the operations have effects, which are outside proofs, `rules.md` C.5): it reads at most `buf.len` bytes into the front of `buf` and returns `Ok(n)` with `0 <= n <= buf.len`. `Ok(0)` with a non-empty `buf` means end of stream; with an empty `buf` it means nothing. An `Err` with kind `Interrupted` means no bytes were read and the call may be retried; any other `Err` leaves the stream in an implementation-defined state and `buf` contents unspecified. It may block. A short read is not an error.

**`Writer.write` contract**: it writes a prefix of `buf` and returns its length `n` (`0 <= n <= buf.len`; `Ok(0)` for a non-empty `buf` is reported by `write_all` as `WriteZero`). `flush` pushes buffered bytes toward the destination and returns when they are accepted; it is a no-op for an unbuffered writer. Both may block.

Both requirements are object-safe (`Self` only as the receiver, `spec/generics.md` §5): `std/fmt` holds a `dyn_mut(a, Writer)`.

Satisfactions written by this module (the unit of the requirement, or of the type's head, `rules.md` H.3):

```
satisfy(a: lifetime) Reader(SliceReader(a)) { const read = SliceReader(a).read; }
satisfy(a: lifetime) Writer(SliceWriter(a)) { const write = SliceWriter(a).write; const flush = SliceWriter(a).flush; }
satisfy Error(IoErr)                         { const message = IoErr.message; }
```

Written elsewhere, each in the unit of its head type: `Writer(Vec(u8))` in `std/vec` and `Writer(String)` in `std/str` (they append; an allocation failure is `Err(IoErr { kind: OutOfMemory })`, never a trap), `Reader`/`Writer` for the standard streams and buffers in `std/io`, for `File` in `std/fs`, for sockets in `std/net`, for pipes in `std/process`. Together with `std/fmt` formatting into any `Writer`, this replaces the `FmtSink` and `IoSink` of earlier drafts (Q171).

## Functions and methods

```
pub fn SliceReader(a: lifetime).new(data: slice(a, u8)) -> SliceReader(a);
pub fn SliceReader(a: lifetime).read(self: mut(SliceReader(a)), buf: ^[]u8) -> Result(usize, IoErr);
pub fn SliceReader(a: lifetime).remaining(self: ref(SliceReader(a))) -> usize;

pub fn SliceWriter(a: lifetime).new(buf: slice_mut(a, u8)) -> SliceWriter(a);
pub fn SliceWriter(a: lifetime).write(self: mut(SliceWriter(a)), buf: []u8) -> Result(usize, IoErr);
pub fn SliceWriter(a: lifetime).flush(self: mut(SliceWriter(a))) -> Result(void, IoErr);
pub fn SliceWriter(a: lifetime).written(a2: lifetime, self: ref(a2, SliceWriter(a))) -> slice(a2, u8);
pub fn SliceWriter(a: lifetime).len(self: ref(SliceWriter(a))) -> usize;

pub fn read_exact(R: type, r: mut(R), buf: ^[]u8) -> Result(void, IoErr) where Reader(R);
pub fn write_all(W: type, w: mut(W), buf: []u8) -> Result(void, IoErr) where Writer(W);
pub fn write_str(W: type, w: mut(W), s: str) -> Result(void, IoErr) where Writer(W);
pub fn copy_all(R: type, W: type, r: mut(R), w: mut(W)) -> Result(u64, IoErr) where Reader(R), Writer(W);

pub fn IoErr.message(a: lifetime, self: ref(a, IoErr)) -> str(a);          // a str(static) per kind
pub fn IoErr.from_errno(e: c_int) -> IoErr;
pub fn IoErr.from_status(status: c_int, raw: c_int) -> IoErr;
```

- `SliceReader.read` copies `min(buf.len, remaining)` bytes and advances; O(n); `Ok(0)` only at the end. `SliceWriter.write` copies `min(buf.len, free)` bytes and returns that count; when `buf` is non-empty and no room is left it returns `Err(WriteZero)` (an earlier call that fitted only a prefix returned `Ok(n)` with `n < buf.len`, so `write_all` into a full buffer fails with `WriteZero` after the bytes that fitted were written). `flush` is a no-op. `written` is the bytes written so far, borrowing the writer. None allocates or traps.
- `read_exact` fills `buf` completely, retrying short reads and `Interrupted`; end of stream first gives `Err(UnexpectedEof)` (the bytes read so far stay in `buf`).
- `write_all` loops `write` until `buf` is written, retrying `Interrupted`; `Ok(0)` from `write` is `Err(WriteZero)`. `write_str` is `write_all` over the bytes of `s`. They do not flush.
- `copy_all` reads with an internal stack buffer (no allocation) and writes until end of stream; returns the byte count.
- These helpers are as cancellable as the `Reader`/`Writer` they call: they propagate `Err(Cancelled)` from it. `read_to_end` (which grows a `Vec(u8)`) and the buffered adapters are in `std/io`.
- `IoErr.from_errno` is the `std/error` errno mapping applied to I/O kinds (`ENOENT` to `NotFound`, `ENOTEMPTY` to `DirectoryNotEmpty`, `ETIMEDOUT` to `TimedOut`, `ENOMEM` to `OutOfMemory`, `EADDRINUSE` to `AddrInUse`, `ECONNREFUSED` to `ConnectionRefused`, `ECONNRESET` to `ConnectionReset`, and so on); C99 defines only `EDOM`, `ERANGE`, `EILSEQ`, so every other value is platform-defined and unknown values map to `Other`. `os` is `e` as an `i32`.
- `IoErr.from_status(status, raw)` is the pure-data mapping of the OS binding's portable status codes (`spec/bindings.md` §3.2, which keeps the C names and the numbering and refers here for the SafeC side) to kinds, with `os = raw`: `SC_E_NOTFOUND` to `NotFound`, `SC_E_PERMISSION` to `PermissionDenied`, `SC_E_EXISTS` to `AlreadyExists`, `SC_E_NOTDIR` to `NotDirectory`, `SC_E_ISDIR` to `IsDirectory`, `SC_E_NOTEMPTY` to `DirectoryNotEmpty`, `SC_E_INVAL` to `InvalidInput`, `SC_E_INTR` to `Interrupted`, `SC_E_AGAIN` to `WouldBlock`, `SC_E_TIMEDOUT` to `TimedOut`, `SC_E_PIPE` to `BrokenPipe`, `SC_E_CONNREFUSED` to `ConnectionRefused`, `SC_E_CONNRESET` to `ConnectionReset`, `SC_E_ADDRINUSE` to `AddrInUse`, `SC_E_ADDRNOTAVAIL` to `AddrNotAvailable`, `SC_E_UNSUPPORTED` to `Unsupported`, `SC_E_NOMEM` to `OutOfMemory`, `SC_E_CANCELLED` to `Cancelled`, `SC_E_OTHER` and any unknown value to `Other`. `status` is the absolute value of the (negative) status the binding returned. The function lowers to a C `switch` over the `SC_E_*` macros of `safec_os.h`, which are constants only: it calls no libsafec function, so using it is not binding-backed and links nothing (the capability rule of `spec/bindings.md` §1.4). The hosted modules call it; no module maps an unclassified error to `Other` for want of a kind.

**Library policy (Q173, append-only).** Kinds may be added, at the end; they are never renamed, removed or renumbered, because numbering is part of the contract (`E.from_int`/`as`, `language.md` §4.3b). The same policy holds for every library kind enum marked `pragma(non_exhaustive)` (`FmtErr`, `Utf8ErrKind`, `log.Level`) and is stated in `lib/README.md` Conventions. The listing of `IoErrKind` above is the numbering (`NotFound` is 0), and `Other` is a name, not a sentinel, so a later kind is declared after it.

## Errors

- `IoErr` (§Types) is the error type of every fallible operation of the I/O modules. It satisfies `Error` and is converted at `?` through user `ErrFrom(E, IoErr)` satisfactions (`spec/errors.md` §2.2); the I/O modules share it, so `?` composes across them without conversions.
- Diagnostics raised by misuse: E505 (a type used with a helper without `Reader`/`Writer`), E001 (a second use of a reader or writer while a borrow of it, such as `written`, is live).
- Traps: none. No operation allocates.

## Safety

The module has a small `unsafe` surface, internal only: copying between slices with `mem.copy` semantics, and building the `slice(a2, u8)` of `written` over bytes just written (the safe API keeps `len <= buf.len` and the lifetime of the borrow). No `unsafe satisfy`.

## C lowering and platform

- Pure C99. `SliceReader` lowers to `{ const uint8_t *p; size_t n; size_t pos; }`, `SliceWriter` to `{ uint8_t *p; size_t n; size_t len; }`, `IoErr` to `{ int kind; int os; }` (the kind as the enum's integer type, `language.md` §4.3b).
- No `<stdio.h>`, no allocator, no OS and no `errno`: available unchanged on freestanding targets. Nothing in the module is binding-backed (Q171).

## Examples

```
include(std/rw.sc);

fn copy_into(src: []u8, dst: slice_mut(_, u8)) -> Result(usize, IoErr) {
    var r = SliceReader.new(src);
    var w = SliceWriter.new(dst);
    copy_all(^r, ^w)?;               // Err(WriteZero) if dst is too small
    return Ok(w.len());
}
```

## Open questions

None. (Resolved here: L-io-4 and L-io-1 of `io.md`, Q171.)
