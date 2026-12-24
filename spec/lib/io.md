# std/io: standard streams, whole-file helpers, `BufReader`/`BufWriter`

- **Tier:** 2 (it allocates: `BufReader` and `BufWriter` own a `Vec(u8)`, `read_file` returns one). The standard streams, `read_file`, `write_file`, `append_file` and `print*` are binding-backed: the OS family `sc_os_*` (the stdio lock) and the target capability `c_stdio` (`spec/bindings.md` §1.4). Importing the module is never E214; using one of those items without them is.
- **Depends on:** `std/rw` (`Reader`, `Writer`, `IoErr`), `std/vec` (`Vec(u8)`), `std/str` (`String`), `std/fmt` (`Format`, `FmtErr`: `print*` format straight into the C stream, §4). `std/fs` (`File`), `std/net`, `std/process` implement `Reader`/`Writer` for their types and depend on `std/rw`, not on this module.
- **Replaces:** `<stdio.h>`: `stdin`/`stdout`/`stderr`, `fread`/`fwrite`/`fgets`/`fflush`, `puts`/`fputs`, whole-file `fopen`/`fread`/`fclose` idioms.

## 1. Purpose and scope

Byte streams. `println` and `eprintln` for text, `read_file` and `write_file` for whole files, the standard streams, and buffered adapters over any `Reader` or `Writer`. The protocols themselves, `IoErr` and the in-memory reader and writer are the Tier 1 module `std/rw`. Formatting itself (`snprintf` replacement) belongs to `std/fmt`; every `Writer` is a legal destination for it (§4).

Not provided: file handles, metadata, directories (`std/fs`), paths (`std/path`), sockets (`std/net`), processes (`std/process`), terminal control, text decoding (`std/utf8`), asynchronous I/O. Text is bytes: nothing here checks UTF-8 (`language.md` §4.4).

## 2. Import

```
use io = include(std/io.craft);        // io.println, io.read_file, io.Reader, ...
include(std/io.craft);                  // println, read_file, BufReader, BufWriter, ...
```

After import: the functions of §6, `Stdin`, `Stdout`, `Stderr`, `BufReader`, `BufWriter`, and the implementations of §4. `Reader`, `Writer`, `IoErr`, `IoErrKind`, `SliceReader` and `SliceWriter` are declared in `std/rw` and are not re-exported; a unit that names them includes `std/rw.craft` too.

## 3. Types

```
pub struct Stdin  { /* private, zero-sized in effect */ }
pub struct Stdout { /* private */ }
pub struct Stderr { /* private */ }
pub struct BufReader(R: type) { /* private: inner: R, buf: Vec(u8), pos: usize, end: usize */ }
pub struct BufWriter(W: type) { /* private: inner: Option(W), buf: Vec(u8) */ }
pub struct Lines(a: lifetime, R: type) { /* private: reader: mut(a, BufReader(R)), done: bool */ }
```

`IoErr` is the type named by the anchor (`Result(Vec(u8), IoErr)`); it and `IoErrKind` are declared in `std/rw` (`rw.md` §Types), which also holds the status-code mapping of `spec/bindings.md` §3.2 as pure data (`IoErr.from_status`).

| Property | `Stdin`/`Stdout`/`Stderr` | `BufReader(R)` | `BufWriter(W)` |
|---|---|---|---|
| `Copy` / `Zeroable` | yes / yes | no / no | no / no |
| `Drop` | no | yes, always an owner: it owns `buf: Vec(u8)`, so it drops `buf` and the inner reader, like `BufWriter` | yes: flushes best effort, then drops the inner writer |
| `Send` / `Sync` | yes / yes (the platform stream layer serialises calls, §9) | `Send` when `R` is; never `Sync` | `Send` when `W` is; never `Sync` |
| GC-carrying | no | when `R` is | when `W` is |
| Variance | none | invariant in `R` | invariant in `W` |

`BufReader` and `BufWriter` own their inner stream by value; borrow a stream by wrapping `mut(a, W)` in a user type that implements `Writer`/`Reader`, or use the helper functions of `std/rw` and §6.3, which take the stream by `mut`.

## 4. Implementations and formatting

The protocols `Reader` and `Writer`, their contracts, `SliceReader` and `SliceWriter` are in `std/rw` (`rw.md` §Protocols). Implementations written by this module (the unit of the type's head, `rules.md` H.3 place 2):

```
implement Reader(Stdin)                  { const read = Stdin.read; }
implement Writer(Stdout)                 { const write = Stdout.write; const flush = Stdout.flush; }
implement Writer(Stderr)                 { ... }                                // unbuffered
implement(R: type) Reader(BufReader(R)) where Reader(R)  { const read = BufReader(R).read; }
implement(W: type) Writer(BufWriter(W)) where Writer(W)  { const write = BufWriter(W).write; const flush = BufWriter(W).flush; }
```

`Writer(Vec(u8))` is written by `std/vec` and `Writer(String)` by `std/str`; `Error(IoErr)` by `std/rw`. `std/fs` writes `Reader(File)`/`Writer(File)`, `std/net` and `std/process` their own: each lies in the unit that declares the type (place 2).

**Formatting.** There is no formatting adapter: `std/fmt` formats into any `W` with `Writer(W)` (`fmt.write(^w, &v)`), so `Stdout`, `Stderr`, `BufWriter(W)`, `File`, `String`, `Vec(u8)` and `SliceWriter` are destinations directly, and `FmtErr.Sink(IoErr)` carries the writer's error unchanged. `FmtSink`, `IoSink` and `io.write_fmt` no longer exist.

## 5. Semantics shared by all operations

- **Errors.** Fallible operations return `Result(T, IoErr)`; they never trap for an I/O condition. They trap only on allocation failure (operations that grow a `Vec`/`String`), on a violated `requires`, and on misuse that the type system cannot exclude (stated per operation).
- **Cancellation.** The C99 lowering of every operation here calls a blocking C library function, which does not observe the cancellation flag (`concurrency.md` §4, "blocking foreign calls are not cancellable"). **No operation of this module is a cancellation point** in the portable lowering: it does not return `Cancelled` and a `scope timeout(d)` waits for it at the barrier. `IoErrKind.Cancelled` exists for `Reader`/`Writer` implementations that are cancellable (`std/net` sockets, `std/process` pipes, user types): generic code that propagates `IoErr` with `?` then propagates cancellation unchanged. `Stdin.read` goes through C stdio and is **not** a cancellation point, and the standard streams, `print*` and the whole-file helpers are not either; the normative list of cancellation points of the OS binding is `spec/bindings.md` §3.4, and a raw `io.stdin_raw()` read through the OS binding is not part of this specification.
- **Interruption.** `EINTR` is retried internally by the helper functions of §6.3 and `read_file`/`write_file`; the primitive `read`/`write` of the types may return `Interrupted`.
- **Allocation.** Stated per operation; an allocating operation traps on failure like `box` (`language.md` §11.2).
- **No hidden global state** other than the C stream objects behind `Stdin`/`Stdout`/`Stderr`.

## 6. Functions and methods

### 6.1 Text output (anchor; variadic since)

`print`, `println`, `eprint` and `eprintln` are compile-time functions with a rest parameter (`language.md` §3.1): they take any number of arguments of any types that implement `fmt.Format`, and write them separated by one space. The anchor's `println(s: str)` and `eprintln(s: str)` are the one-argument case and keep their meaning.

```
pub comptime fn print(args: ...expr) -> stmt;          // args to standard output, separated by ' '
pub comptime fn println(args: ...expr) -> stmt;        // same, then '\n'
pub comptime fn eprint(args: ...expr) -> stmt;         // to standard error
pub comptime fn eprintln(args: ...expr) -> stmt;       // same, then '\n'
pub comptime fn try_print(args: ...expr) -> expr;      // as print; the expression has type Result(void, IoErr)
pub comptime fn try_println(args: ...expr) -> expr;    // as println; Result(void, IoErr)
pub fn flush_stdout() -> Result(void, IoErr);  //

// Expansion support, public because expansions name it; not meant to be called directly:
pub struct Printer { /* private: stream, first: bool, err: Option(IoErr); holds the stdio lock */ }
pub fn Printer.begin(to_stderr: bool) -> Printer;
pub fn Printer.arg(T: type, self: mut(Printer), v: ref(T)) where fmt.Format(T);
pub fn Printer.arg_with(T: type, self: mut(Printer), v: ref(T), spec: fmt.FmtSpec) where fmt.Format(T);
pub fn Printer.arg_width(T: type, self: mut(Printer), v: ref(T), width: i32, spec: fmt.FmtSpec) where fmt.Format(T);
pub fn Printer.write_byte(self: mut(Printer), b: u8);
pub fn Printer.end(self: Printer, newline: bool) -> Result(void, IoErr);
fn Printer.release(self: mut(Printer));          // private: unlocks if still held
implement Drop(Printer) { const drop = Printer.release; }    // releases the stdio lock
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

`print` passes `false` to `end`; `eprint`/`eprintln` pass `true` to `begin`; `try_print`/`try_println` expand to the same block as an expression whose tail is `p.end(...)` instead of the `or else` statement. The names `p` and `Printer` written by the expansion are hygienic: an argument that mentions a caller variable named `p` refers to the caller's `p`. Each argument is spliced with its call-site safety context, so `io.println(*q)` with a raw pointer `q` still needs `unsafe` at the call.

**Semantics.**
- **Arguments** are evaluated left to right, each just before it is written; each is borrowed (`&(ai)`), never moved, so `io.println(name)` leaves a `String` `name` usable. A non-place argument (`io.println(make_string())`) is a temporary that lives until the end of its `p.arg(...)` statement.
- **Formatting** is each argument's `fmt.Format` implementation with the default `FmtSpec` (`Display`), following the rendering rules of `spec/lib/fmt.md` (§Rendering rules of the provided implementations): `str` and `String` as their bytes, without quotes; integers in decimal; `bool` as `true`/`false`; `char` as its UTF-8 encoding. An argument whose type has no `Format` implementation is E505 at that argument (the diagnostic names its position in the call). For another layout (hex, width, precision), format into a buffer first with `fmt.format_to_str` and an `FmtSpec`, and pass the resulting `str`.
- **Separator and end:** one space between consecutive arguments, nothing before the first; `println`/`eprintln` then write `'\n'`. With no arguments, `print` writes nothing and `println` writes `'\n'`.
- **Errors:** `print`, `println`, `eprint` and `eprintln` ignore write failures (anchor: they return `void`). After the first failure the remaining arguments are still evaluated but not written. `try_print`/`try_println` return that first failure as `Err(IoErr)`.
- **Atomicity:** `Printer.begin` takes the process-wide stdio lock (`sc_stdio_lock`, `os.md` §9.2), and `Printer.end` (or the drop of the `Printer`) releases it, so the output of one call is never interleaved with another task's `print`. The lock is **recursive** (POSIX `flockfile` semantics), so an argument whose evaluation itself prints does not deadlock; its output appears in the middle of the line. Taking the lock is not a cancellation point.
- **Cost:** no allocation (each argument is formatted straight into the C stream through a private `Writer` over it, §4); O(total output). Not cancellation points.

Standard output keeps the buffering of the C `stdout` object (line-buffered on a terminal, fully buffered otherwise) and is flushed at normal program exit; standard error is unbuffered. A trap does not flush `stdout` (`language.md` §14.4). Bytes are written as given, including embedded NULs; text need not be UTF-8.

**Flushing at exit.** Nothing in Craft flushes `stdout` at the end of the program: no Craft global is dropped and there is no exit hook, so the flush is the C runtime's, at normal exit through `main` returning or `exit()`. A user `BufWriter` held in a global is never flushed at exit (its `Drop` never runs); flush it explicitly. `os.exit` must end through C `exit()` so that stdio is flushed (`os.md` §6.3).

### 6.1.1 Compile-time `printf` / `eprintf` / `fprintf`

```
pub comptime fn printf(fmt: str, args: ...expr) -> stmt;
pub comptime fn eprintf(fmt: str, args: ...expr) -> stmt;
pub comptime fn fprintf(w: expr, fmt: str, args: ...expr) -> stmt;
```

`printf` writes to standard output under the same process-wide stdio lock as `println`; `eprintf` writes to standard error under that lock; `fprintf(^writer, ...)` writes to the given writer view (`w` is an exclusive writer expression such as `^out`; `fprintf` does not take the stdio lock). All three are compile-time macros. The format string must be a compile-time `str`; it is parsed at compile time and each conversion expands to a `fmt.Formatter`/`Printer` write with a **literal `fmt.FmtSpec`** constructed by the macro. A runtime format string is not accepted, and there is no C varargs call.

Supported conversions:

- `%d`, `%i`: signed integer (`Display`)
- `%u`: unsigned integer (`Display`)
- `%x`, `%X`: lower/upper hexadecimal
- `%o`: octal
- `%b`: binary (Craft extension)
- `%f`, `%F`: fixed decimal (default precision 6)
- `%e`, `%E`: decimal exponent (default precision 6)
- `%g`, `%G`: `Display` with precision (`fmt.FmtKind.Display`)
- `%s`: text (`str` / `String`)
- `%c`: character (`char`)
- `%p`: pointer address (lower hexadecimal with `alt`)
- `%%`: a literal `%`

AC conversion supports the flags `-` (left align), `+` (sign), `0` (zero pad), `#` (alternate prefix) and space (ignored), a decimal width, `.precision`, and the `%*` dynamic width form (one preceding `i32` argument; a negative width means left alignment). C length modifiers (`l`, `ll`, `h`, `hh`, `z`, `j`, `t`, `L`) are accepted and ignored because Craft argument types already carry the width. Dynamic `.*` precision, `%n`, and unknown conversions are compile-time errors; a missing or extra argument, or an argument whose type does not implement `fmt.Format(T)`, is diagnosed at the call (E505 for the missing `Format` implementation; other arity/format errors are compile-time errors in the expansion).

Example:

```craft
io.printf("x = %d, y = %.2f, s = %5s\n", 42, 1.5, "ab");
io.eprintf("failed: %s\n", "reason");
var out = io.stdout();
io.fprintf(^out, "value = %#x\n", 255);
```

`printf`/`eprintf` ignore write failures like `print`/`println`. The macro-generated literal `FmtSpec` means there is no runtime construction of `FmtSpec` for fixed-width/precision conversions; only `%*` width adjusts a copy of the spec at run time through `Printer.arg_width`.

### 6.2 Whole files (anchor)

```
pub fn read_file(path: str) -> Result(Vec(u8), IoErr);
pub fn write_file(path: str, data: []u8) -> Result(void, IoErr);
pub fn append_file(path: str, data: []u8) -> Result(void, IoErr);       //
```

- `read_file` opens `path` for reading in binary mode, reads to end of file, closes it, and returns the bytes. It allocates O(file size) (growing geometrically when the size is unknown); traps on allocation failure; returns `Err` for open/read failures (`NotFound`, `PermissionDenied`, `IsDirectory`, ...). The file is closed on every path.
- `write_file` creates or truncates `path` and writes all of `data`, then closes. A partial write is `Err` and leaves the file in an unspecified state; it is not atomic (write a temporary and rename with `std/fs` for that). `append_file` opens for append, creating the file.
- `path` is a `str` holding the platform's path bytes, with no NUL (`InvalidInput` otherwise); `std/path` and `std/fs` offer typed paths. A `str` is not NUL-terminated, so a copy is made for the C call (`CString.from_str`, `std/str`).
- Neither is a cancellation point (§5). Binary mode, no newline translation.

### 6.3 `read_to_end` ()

```
pub fn read_to_end(R: type, r: mut(R), out: mut(Vec(u8))) -> Result(usize, IoErr) where Reader(R);
```

- `read_to_end` appends everything until end of stream to `out` and returns the count appended; O(n), allocates (geometric growth, traps on failure). It is as cancellable as the `Reader` it calls.
- The allocation-free helpers `read_exact`, `write_all`, `write_str` and `copy_all` are in `std/rw` (`rw.md` §Functions and methods).

### 6.4 Standard streams

```
pub fn stdin() -> Stdin;   pub fn stdout() -> Stdout;   pub fn stderr() -> Stderr;
pub fn Stdin.read(self: mut(Stdin), buf: ^[]u8) -> Result(usize, IoErr);
pub fn Stdout.write(self: mut(Stdout), buf: []u8) -> Result(usize, IoErr);
pub fn Stdout.flush(self: mut(Stdout)) -> Result(void, IoErr);
pub fn Stderr.write(self: mut(Stderr), buf: []u8) -> Result(usize, IoErr);
pub fn Stderr.flush(self: mut(Stderr)) -> Result(void, IoErr);
```

() Handles are zero-sized markers; any number may exist, and they share the C stream state. `Stdin.read` blocks until at least one byte, end of file, or an error; it is not a cancellation point in the portable lowering (§5). `Stdout.write` uses the buffered C stream (the number written is `buf.len` on success); `Stderr.write` is unbuffered.

### 6.5 `BufReader`, `BufWriter` ()

```
pub fn BufReader(R: type).new(inner: R) -> BufReader(R) where Reader(R);             // default capacity 8192 bytes
pub fn BufReader(R: type).with_capacity(cap: usize, inner: R) -> BufReader(R) where Reader(R);   // cap == 0 is treated as 1
pub fn BufReader(R: type).read(self: mut(BufReader(R)), buf: ^[]u8) -> Result(usize, IoErr);
pub fn BufReader(R: type).fill_buf(a: lifetime, self: mut(a, BufReader(R))) -> Result(slice(a, u8), IoErr);
pub fn BufReader(R: type).consume(self: mut(BufReader(R)), n: usize) requires(n <= self.buffered());
pub fn BufReader(R: type).buffered(self: ref(BufReader(R))) -> usize;
pub fn BufReader(R: type).read_until(self: mut(BufReader(R)), delim: u8, out: mut(Vec(u8))) -> Result(usize, IoErr);
pub fn BufReader(R: type).read_line(self: mut(BufReader(R)), out: mut(Vec(u8))) -> Result(usize, IoErr);
pub fn BufReader(R: type).lines(a: lifetime, self: mut(a, BufReader(R))) -> Lines(a, R);
pub fn BufReader(R: type).into_inner(self: BufReader(R)) -> R;

pub fn BufWriter(W: type).new(inner: W) -> BufWriter(W) where Writer(W);
pub fn BufWriter(W: type).with_capacity(cap: usize, inner: W) -> BufWriter(W) where Writer(W);
pub fn BufWriter(W: type).write(self: mut(BufWriter(W)), buf: []u8) -> Result(usize, IoErr);
pub fn BufWriter(W: type).flush(self: mut(BufWriter(W))) -> Result(void, IoErr);
pub fn BufWriter(W: type).into_inner(self: BufWriter(W)) -> Result(W, IoErr);
```

- `BufReader.fill_buf` returns the buffered bytes, reading from the inner reader only when the buffer is empty (an empty slice means end of stream). The slice borrows the `BufReader`; `consume(n)` marks `n` bytes used and needs `^self`, so it is E001 while the slice is live. `read` copies from the buffer, and when the buffer is empty and `buf` is at least as large as the buffer capacity it reads directly into `buf`.
- `read_until` appends bytes up to and including `delim` (or to end of stream) to `out` and returns the number appended (0 at end of stream). `read_line` is `read_until(10, ...)` (byte value of `\n`); line text is bytes, not validated (`String.from_bytes` in `std/str` makes a `String`). A line longer than memory traps on allocation failure.
- `lines` returns a `Lines(a, R)` that borrows the `BufReader` for `a` and implements the prelude `Iterator(Lines(a, R), Result(String, IoErr))`: each step reads one line, the line terminator is `\n`, a trailing `\r` is stripped (so `\r\n` is accepted), and the terminator is not part of the `String`. It allocates one `String` per line (a line longer than memory traps on allocation failure); a final line without a terminator is yielded; invalid UTF-8 is an `Err` of kind `InvalidData`; a read error is yielded once as `Err` and ends the iteration. `lines` is the `String` counterpart of `read_line`.
- `BufWriter.write` appends to the buffer and flushes to the inner writer when the buffer would overflow; a `buf` at least as large as the capacity is written through. `flush` writes the buffer then flushes the inner writer. Drop flushes ignoring errors (use `into_inner` or `flush` to observe them).
- `into_inner` of a `BufReader` returns the inner reader and **discards** buffered unread bytes; of a `BufWriter` flushes first and returns `Err` if that fails, in which case the inner writer is dropped.
- Allocation: the buffer is one `Vec(u8)` allocated by the constructor (trap on failure); no per-call allocation except `read_until`/`read_line` growing `out`. Complexity O(n) over bytes moved.

### 6.6 Errors from the platform

`IoErr.message`, `IoErr.from_errno` and the status-code mapping `IoErr.from_status` are in `rw.md` §Functions and methods. The hosted modules build `IoErr` from the binding's portable status codes with `from_status` (`spec/bindings.md` §3.2).

## 7. Errors

- `IoErr` (`rw.md`) is the error type of every fallible operation. It implements `Error` and is converted at `?` through user `ErrFrom(E, IoErr)` implementations (`spec/errors.md` §2.2).
- Diagnostics raised by misuse: E505 (a type used with a helper without `Reader`/`Writer`), E001 (`consume` or any `^reader` operation while a `fill_buf` slice is live), E002 (use of a `BufReader`/`BufWriter` after `into_inner`).
- Traps: allocation failure; failed `requires` of `consume`.

## 8. Safety

- The `unsafe` surface is internal: calls to C stdio (`fopen`, `fread`, `fwrite`, `fclose`, `fflush`) with pointers derived from slices, and `CString` for paths. The public API is safe.
- Invariants: a file opened by `read_file`/`write_file` is closed on every path; `BufReader` keeps `pos <= end <= buf.len`; `BufWriter` keeps `buf.len <= capacity`; a `BufWriter` whose inner writer was taken by `into_inner` is not dropped twice (the field is an `Option`, moved out with `take`).
- No `unsafe implement`: the stream handles are `Send`/`Sync` by the structural rule (they hold no pointer); the stdio locking they rely on is the platform's (§9).

## 9. C lowering and platform

- Standard streams are the C99 `stdin`, `stdout`, `stderr` objects (`<stdio.h>`, capability `c_stdio`); `println` lowers to `sc_stdio_lock`, one `fmt` write per argument through a private `Writer` over the C stream (`fwrite` of the formatted bytes, `fputc(' ')` between arguments), `fputc('\n')` and `sc_stdio_unlock`; whole files use `fopen(path, "rb"/"wb"/"ab")`, `fread`, `fwrite`, `fclose`. The C99 library does not make stream calls thread-safe; a thread binding (`concurrency.md` §1) over POSIX or C11 does (POSIX `flockfile` semantics), and `single` has no concurrency. Programs that print from several tasks rely on that.
- `errno` after a failing call is mapped by `IoErr.from_errno`; `errno` is read through the libcraft shim `sc_errno_get`/`sc_errno_set` and the safe `errno()` of `std/error` (`error.md`).
- Freestanding targets: importing the module is allowed. `read_file`, `write_file`, `append_file`, the stream handles and `print*` are binding-backed (OS family, capability `c_stdio`), so a use without them is E214 at the use (`spec/bindings.md` §1.4, §1.5). `BufReader` and `BufWriter` need only an allocator and a `Reader` or `Writer` and work everywhere.

## 10. Examples

```
use io = include(std/io.craft);
use rw = include(std/rw.craft);

fn main() -> i32 {
    const raw = io.read_file("config.json") or else (e) {
        io.eprintln("cannot read config.json");
        return 2;
    };
    io.println("read ok");

    var out = BufWriter(Stdout).new(io.stdout());
    rw.write_str(^out, "line one\n") or else (e) { return 1; };    // the helper takes the writer by mut borrow
    out.flush() or else (e) { return 1; };
    return 0;
}

fn count_lines(data: []u8) -> usize {
    var r = BufReader.new(rw.SliceReader.new(data));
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
