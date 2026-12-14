// source: refs/rust/src/llvm-project/clang/test/Sema/tls.c
// tags: sema
// review: fixed E401 migration: 3 accesses to mutable var global `x` wrapped in the statement form `unsafe { ... }`
// c-note: upstream is one line `__thread int x;` driven by ten RUN lines
// over triples (linux x86_64/i386 ok, darwin10 fail / macos10.7 ok,
// win32 ok, openbsd ok, haiku ok) checking per-target TLS support.
// SafeC has no __thread/TLS spelling and no per-target matrix, following
// ok_darwin-tls.sc: __thread dropped, x is a plain item-level var, the
// target matrix collapses (supported on the host target is the only
// case that can build+run). Added fn main() -> i32 (upstream has none)
// checking x starts 0 and is writable.
var x: i32 = 0;
fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if (x != 0) { bad += 1; } }
    unsafe { x = 7; }
    unsafe { if (x != 7) { bad += 1; } }
    return bad;
}
