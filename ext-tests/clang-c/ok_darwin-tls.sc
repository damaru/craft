// source: refs/rust/src/llvm-project/clang/test/Sema/darwin-tls.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `wibble` became const; 3 accesses to var global `a` wrapped in the statement form `unsafe { ... }`
// c-note: upstream has no executable behaviour: `__thread int a;` plus a
// stray implicit-int declaration `wibble;`, driven by 17 RUN lines that
// check per-target (macosx10.6/10.7, ios7.1..10.0, arm64/xros, watchos,
// thumbv7s/v7k, i386 simulator) whether clang rejects thread-local
// storage. SafeC has no __thread/TLS spelling and no per-target RUN
// matrix, so __thread is dropped (a is a plain item-level var), the
// target/version matrix collapses to nothing, and `wibble;` (implicit
// int in C) becomes an explicit `const wibble: i32 = 0;` (read-only, so
// const). An ok_ file must be well formed, so the implicit-int form is not
// kept. main is added
// (C test has none) and checks both globals start at 0 and that a is
// writable.
var a: i32 = 0;
const wibble: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if (a != 0) { bad += 1; } }
    if (wibble != 0) { bad += 1; }
    unsafe { a = 7; }
    unsafe { if (a != 7) { bad += 1; } }
    return bad;
}
