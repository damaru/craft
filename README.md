# Craft

**Craft** is a systems programming language built on C's mental model that compiles to portable **C99**. It keeps C's direct control over memory layout, explicit allocation, and zero-hidden-runtime workflow, while replacing C's unsafe, implicit, and inconsistent parts with:

- **Static memory safety without hidden runtime state** — affine ownership (`own(T)`), non-lexical shared (`&x`) and exclusive (`^x`) borrows, static edge-inserted drops (zero drop flags), explicit `Arena`, `Rc`/`Arc`, and opt-in Boehm `gc(T)`.
- **Explicit, predictable semantics** — fixed-width integers with wrapping overflow (no signed-overflow UB), checked bounds/division/shifts that trap cleanly, no implicit numeric conversions (`as` required), and `Zeroable`-checked initialization.
- **No C preprocessor** — hygienic `macro` / `comptime fn` metaprogramming with typed `quote { ... }` splices, compile-time `when`, reflection (`std/meta`), and derives (`std/derive`), plus direct C header interop via `cinclude(...)` and `extern "C"`.
- **Generics, requirements & sized trait objects** — parenthesized compile-time parameters `(T: type, a: lifetime, const N: usize)`, `requirement`/`satisfy` with modular coherence, and two-pointer `dyn_ref`/`dyn_mut`/`dyn_own` trait objects (no `?Sized` / DST complexity).
- **Value-based error handling** — `Result(T, E)` (sugar `T or E`) and `Option(T)` with `?`, `or` / `or else (e) { ... }`, and block-scoped `defer` / error-only `defer (e) { ... }`. No exceptions or hidden unwinding.
- **Colour-free structured concurrency** — lexical `scope [timeout(...)] { ... }`, `start` (fail-fast) and `spawn` (handle-owned), scoped stack borrows (`ref(s, T)`, disjoint `mut(s, T)`), `Send`/`Sync`, `select`, channels, and atomics — no `async`/`await`.
- **Integrated contracts & machine-checked proofs** — `requires(...)`, `ensures((r) => ...)`, `theorem`, and explicit discharge modes (`by proof`, `by test(...)`, `by assume(...)`, `by check(...)`), erased before C99 emission and independently verifiable by `craft --judge`.

---

## Read the Book

The best way to learn Craft is **[The Craft Programming Language](book/index.md)** in [`book/`](book/):

- **[Table of Contents](book/index.md)** — 12 chapters covering syntax, ownership & borrowing, memory, errors, generics, metaprogramming, contracts & proofs, structured concurrency, unsafe/FFI, and tooling.
- **[Chapter 1: A Tutorial Introduction](book/ch01-introduction.md)** — start here for a hands-on walkthrough.
- **[Craft Quick Reference & Grammar](book/llm-guide.md)** — single-page condensed reference, C/Rust/Go/C++ differences, canonical idioms, and complete EBNF grammar (useful for both humans and coding agents).
- **[Compiler Error Reference](book/appendix-c-error-reference.md)** — `E001`–`E617` diagnostics with causes and fixes.

---

## A Taste of Craft

### Hello World

```craft
use io = include(std/io.craft);

fn main() -> i32 {
    io.println("hello, world");
    return 0;
}
```

### Types

```craft
struct Header {
    magic: u32,
    flags: u16,
}

fn infer(a, b) {
    return a + b;
}

fn same(x: i32) -> typeof(x) {
    return x;
}

fn main() -> i32 {
    const step: i32 = 20;
    var f: i32 = 0;
    while f <= 300 {
        f += step;
    }
    const wrapped: u8 = 200 + 100;
    const wide: i32 = (200 as i32) + (100 as i32);
    var h: Header;
    h.flags = 0x06;
    const n = infer(f, wide);
    const layout = sizeof(u32) + alignof(u32);
    return same(n) + (wrapped as i32) + (layout as i32) + (h.magic as i32);
}
```

### Arrays and Slices

```craft
fn sum_slice(xs: []i32) -> i32 {
    var acc: i32 = 0;
    for x in xs {
        acc += x;
    }
    return acc;
}

fn main() -> i32 {
    const a: [4]i32 = [10, 20, 30, 40];
    return sum_slice(a[1..3]);
}
```

### Control Flow

```craft
fn control_flow(var x: i32) -> str {
    defer { x = 0; }
    match x {
        0 => { return "zero"; }
        default => { }
    }
    outer: for i in 0..3 {
        for j in 0..3 {
            if i + j == x { break outer; }
        }
    }
    return "other";
}
```

### Functions, Methods, and Closures

```craft
struct Circle {
    r: f64,
}

fn Circle.area(self: &Circle) -> f64 {
    return 3.141592653589793 * self.r * self.r;
}

fn add(a: i32, b: i32) -> i32 {
    return a + b;
}

fn main() -> i32 {
    var c = Circle { r: 2.0 };
    var sum: i32 = 0;
    const add_to = (x: i32) use [^sum] -> void => { sum += x; };
    add_to(add(1, 2));
    return (c.area() as i32) + sum;
}
```

### Modules and Imports

```craft
use math = include("math.craft");

pub fn twice(x: i32) -> i32 {
    return math.add(x, x);
}
```

### Ownership and Borrowing

```craft
struct Buf {
    ptr: ptr u8,
}

fn buf_drop(self: ^Buf) -> void {
    unsafe { if self.ptr != null { free(self.ptr); } }
}

satisfy Drop(Buf) { const drop = buf_drop; }

fn update_pair(a: ^i32, b: &i32) -> void {
    *a += *b;
}

fn longer(a: lifetime, x: str(a), y: str(a)) -> str(a) {
    if x.len >= y.len { return x; }
    return y;
}
```

### Structs and Unions

```craft
pragma(packed)
struct WireHdr {
    kind: u8,
    len: u32,
}

union FloatBits {
    f: f32,
    u: u32,
}

enum Token {
    Eof,
    Num(i64),
    Ident(str(static)),
}

fn to_bits(x: f32) -> u32 {
    const b = FloatBits { f: x };
    unsafe { return b.u; }
}

fn token_value(t: &Token) -> i64 {
    return match t {
        Token.Eof => { 0 }
        Token.Num(n) => { *n }
        Token.Ident(s) => { s.len as i64 }
    };
}
```

### Arenas, Reference Counting, and GC

```craft
use arena = include(std/arena.craft);
use rc = include(std/rc.craft);

struct Node {
    val: i32,
}

fn arena_sum() -> i32 {
    var a = arena.Arena.new(4096);
    const n = a.alloc(Node { val: 32 });
    const v = n.val;
    a.reset();
    return v;
}

fn shared() -> rc.Rc(i32) {
    return rc.Rc.new(32);
}

fn traced() -> gc(Node) {
    return gc.new(Node { val: 32 });
}
```

### Generics, Requirements, and Traits

```craft
pub struct Stack(T: type) {
    buf: [16]T,
    len: usize,
}

pub fn Stack(T: type).pop(self: ^Stack(T)) -> Option(T) where Copy(T) {
    if self.len == 0 { return None; }
    self.len -= 1;
    return Some(self.buf[self.len]);
}

pub requirement Monoid(T: type) {
    fn empty() -> T;
    fn combine(a: T, b: T) -> T;
    theorem left_id(x: T) -> eq(T, combine(empty(), x), x);
}

pub requirement Shape(T: type) {
    fn area(self: ref(T)) -> f64;
}

struct Rect {
    w: f64,
    h: f64,
}

fn rect_area(self: ref(Rect)) -> f64 {
    return self.w * self.h;
}

satisfy Shape(Rect) { const area = rect_area; }

fn total_area(a: lifetime, items: slice(a, dyn_ref(a, Shape))) -> f64 {
    var acc: f64 = 0.0;
    for s in items {
        acc += s.area();
    }
    return acc;
}
```

### Compile-Time Programming

```craft
use meta = include(std/meta.craft);
use derive = include(std/derive.craft);

struct Header {
    magic: u32,
    len: u32,
}

derive.derive_eq(Header);
meta.static_assert(sizeof(Header) <= 16, "Header grew past 16 bytes");

comptime fn field_count(T: type) -> usize {
    return meta.fields_of(T).len;
}

comptime fn word_bits() -> usize {
    when (sizeof(usize) == 8) { return 64; } else { return 32; }
}

macro log_int(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            io.println(v);
        }
    };
}

const N: usize = field_count(Header);
const DATA = meta.embed("data.bin");
```

### Contracts and Proofs

```craft
fn clamp_inc(n: u32) -> u32
    requires(n < 100)
    ensures((r) => r == n + 1) by test(all())
{
    return n + 1;
}

fn countdown(var n: u32) -> u32 {
    while n > 0 decreases(n) { n -= 1; }
    return n;
}

theorem flip2(b: bool) -> eq(bool, !(!b), b) {
    match b {
        true  => { return refl(); }
        false => { return refl(); }
    }
}

theorem u32_add_zero(x: u32) -> eq(u32, x + 0, x) by assume("prelude identity");

theorem dbl_plus_zero(n: u32) -> eq(u32, dbl(n) + 0, n + n) {
    const h = u32_add_zero(n + n);
    return rewrite(h, refl());
}

theorem count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0 => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}

theorem head_nonempty(xs: []i32, h: holds(xs.len != 0)) -> eq(i32, head_or_zero(xs), xs[0]) {
    if xs.len == 0 { return absurd(h); }
    return refl();
}
```

### Error Handling

```craft
use io = include(std/io.craft);
use rw = include(std/rw.craft);
use errobj = include(std/errobj.craft);

enum AppErr {
    Io(rw.IoErr),
}

satisfy ErrFrom(AppErr, rw.IoErr) {
    const from_err = (e: rw.IoErr) -> AppErr => AppErr.Io(e);
}

fn read_len(path: str) -> usize or AppErr {
    defer (e) { io.eprintln("read failed"); }
    const raw = io.read_file(path)?;
    return Ok(raw.len());
}

fn fail() -> usize or own(errobj.ErrObj) {
    return Err(errobj.here(1, "failed"));
}
```

### Structured Concurrency

```craft
use sync = include(std/sync.craft);
use atomic = include(std/atomic.craft);

enum Msg {
    Add(i32),
    Stop,
}

fn send_work(T: type, x: T) -> void where Send(T) { }

fn worker(ch: ref(sync.Channel(Msg)), out: ref(atomic.Atomic(i32))) -> void {
    var acc: i32 = 0;
    while true {
        select {
            r = ch.recv() => {
                match r {
                    Ok(Msg.Add(n)) => { acc += n; }
                    Ok(Msg.Stop) => { break; }
                    Err(_) => { break; }
                }
            }
            cancelled => { break; }
        }
    }
    out.store(acc, atomic.Ordering.Release);
}

fn run(data: []i32) -> void {
    scope timeout(5s) {
        const a = start sum_slice(data[..]);
        const b = spawn sum_slice(data[..]);
        a.join();
        b.join();
    }
}
```

### C Interop and Unsafe

```craft
cinclude(stdlib.h);

extern "C" {
    fn abs(x: c_int) -> c_int;
}

pub extern "C" fn craft_add(a: c_int, b: c_int) -> c_int {
    return a + b;
}

fn abs_safe(x: c_int) -> c_int {
    unsafe { return abs(x); }
}

var COUNTER: u32 = 0;

fn mmio_bump(reg: ptr u32) -> u32 {
    unsafe {
        const cur = volatile_read(reg);
        volatile_write(reg, cur + 1);
        COUNTER += 1;
        return cur + 1;
    }
}
```

### Dynamic Files

```craft
pragma(dynamic);

use io = include(std/io.craft);
use json = include(std/json.craft);
include(std/dyn.craft);
include(std/str.craft);

fn main() -> i32 {
    const m = { "score": 32 };
    io.println(json.stringify(m).as_str());
    return 0;
}
```

---

## Building & Testing

The Craft compiler (`compiler/`) is written in strict C11 (`-std=c11 -Wall -Wextra -Wpedantic -Werror`) with AddressSanitizer and UndefinedBehaviorSanitizer enabled by default.

```sh
# Build the compiler (build/craft) and helper tools
make -C compiler

# Build the compiler plus the C99 runtime archive (build/libcraft.a)
make -C compiler build

# Build a project with up to N independent units compiled in parallel
# craft build --jobs N main.craft (or -j N / -jN)

# Install the compiler to ~/.local/bin/craft and toolchain assets to
# ~/.local/lib/craft/{std,prelude,runtime,targets,rt}
make -C compiler install
# or from the repository root: make install
# (installs an optimized release compiler; the dev compiler under compiler/build/
#  keeps the sanitizer/debug flags for tests)
# Override the destination with PREFIX=/some/prefix (and DESTDIR=/staging)

# Interfaces default to a per-user content-addressed cache
# ($CRAFT_CACHE_DIR / --cache-dir, else $XDG_CACHE_HOME/craft, else
# ~/.cache/craft). Use --sci-dir DIR for an explicit layout, or --no-cache
# to disable persistent cache reads/writes.
craft build --cache-dir /tmp/craft-cache main.craft
craft cache verify --cache-dir /tmp/craft-cache
craft cache clean  --cache-dir /tmp/craft-cache

# Run the full test suite (unit, conformance, CLI, and fragment tests)
make -C compiler test

# Verify the book (links, example sync, retired-syntax lint, parse-only)
bash book/verify.sh
```

For targeted test runs and the full CI matrix (`gcc`/`clang` × debug/release):

```sh
make -C compiler test-unit                  # C unit tests
make -C compiler test-conf                  # Conformance suite
sh compiler/tests/run.sh -j 8               # Parallel conformance run
sh compiler/ci.sh                           # Full CI matrix
```

---

## Repository Layout

| Path | What it is |
|---|---|
| [`book/`](book/) | **The Craft Programming Language** book (mdBook), standalone verified examples (`book/examples/`), and the single-page [Quick Reference & Grammar](book/llm-guide.md). |
| [`spec/`](spec/) | **Normative language specification**: [`language.md`](spec/language.md), [`grammar.md`](spec/grammar.md), [`borrow-checker.md`](spec/borrow-checker.md), [`rules.md`](spec/rules.md), [`generics.md`](spec/generics.md), [`memory.md`](spec/memory.md), [`errors.md`](spec/errors.md), [`concurrency.md`](spec/concurrency.md), [`bindings.md`](spec/bindings.md), [`modules-and-tooling.md`](spec/modules-and-tooling.md), [`stdlib.md`](spec/stdlib.md), [`dyn.md`](spec/dyn.md), and [`proposals/`](spec/proposals/). |
| [`compiler/`](compiler/) | The C11 `craft` compiler (`src/`), C99 runtime (`runtime/`), prelude (`prelude/`), stdlib (`std/`), tools (`tools/`), architecture & testing docs (`docs/`), and test suites (`tests/`). |
| [`docs/`](docs/) | Compiler design documents (`docs/design/`) and milestone implementation plans (`docs/plans/`). |
| [`ext-tests/`](ext-tests/) | External C/Clang/GCC/Zig test suites ported to Craft. |
| [`research-docs/`](research-docs/) | Non-normative background notes and design surveys. |

---

## Status & Conventions

- **Specification:** Normative text lives in [`spec/`](spec/). Where code or older documents disagree with `spec/`, the specification takes precedence. Design decisions are logged in [`spec/language.md`](spec/language.md) Annex A and [`spec/rules.md`](spec/rules.md); spec ambiguities encountered during compiler implementation are tracked in [`compiler/docs/spec-issues.md`](compiler/docs/spec-issues.md).
- **Compiler:** Actively developed in [`compiler/`](compiler/) across milestones M0–M10 (see [`compiler/docs/architecture.md`](compiler/docs/architecture.md) and [`compiler/docs/testing.md`](compiler/docs/testing.md)).
