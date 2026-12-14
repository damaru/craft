// source: refs/rust/src/llvm-project/clang/test/Sema/attr-tls_model.c
// tags: sema
// review: fixed E401 migration: 3 accesses wrapped in the statement form `unsafe { ... }`; var globals `x`, `y_tls` kept mutable; earlier review: restored the dropped f and x declarations
// c-note: Upstream (-triple x86_64-pc-linux-gnu, -verify -fsyntax-only)
// expects tls_model("global-dynamic") on a function and on a non-thread-
// local variable to error ("only applies to thread-local variables"), no
// diagnostic on static __thread y, and errors on that same y for two
// arguments, a non-string argument, and an unknown model "foobar" (must be
// global-dynamic/local-dynamic/initial-exec/local-exec). SafeC has no
// tls_model attribute or __thread, so the rules are encoded as
// tls_class(kind) -> 0 ok, 1 error, where kind is 0 __thread variable with
// a valid model, 1 tls_model on non-thread-local/non-variable, 2 wrong
// arity/non-string/unknown model; the thread-local variable becomes a
// plain i32 global (y_tls), and f/x keep plain shapes. main added (upstream is -fsyntax-only).
fn tls_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    return 1;
}

var x: i32 = 0;
var y_tls: i32 = 0;

fn f() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (tls_class(1) != 1) { bad += 1; }
    if (tls_class(1) != 1) { bad += 1; }
    if (tls_class(0) != 0) { bad += 1; }
    if (tls_class(2) != 1) { bad += 1; }
    if (tls_class(2) != 1) { bad += 1; }
    if (tls_class(2) != 1) { bad += 1; }
    if (f() != 0) { bad += 1; }
    unsafe { x = 1; }
    unsafe { y_tls = 7; }
    unsafe { if (y_tls != 7) { bad += 1;  }}
    return bad;
}
