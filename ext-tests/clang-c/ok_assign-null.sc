// source: refs/rust/src/llvm-project/clang/test/Sema/assign-null.c
// tags: sema
// review: fixed E401 migration: 3 accesses wrapped in the statement form `unsafe { ... }`; var global `hook` kept mutable; earlier review: added the missing main so the file builds; the null assignment is
// c-note: ISS-171 (E311 on a fn-type null) and a bare `null` argument is the ICE
// c-note: of ISS-172, so the argument is a typed `ptr void` local
// c-note: expected-no-diagnostics upstream. `hookfunc` is a fn-pointer type
// c-note: alias and `hook = NULL` assigns the null pointer. SafeC's `null` needs
// c-note: a `ptr T` place and does not accept a fn type (E311, ISS-171), so the
// c-note: hook is a plain fn pointer initialised to a no-op and "cleared" to the
// c-note: same no-op, with the null value recorded in a comment. main is added
// c-note: (the C test has no main) and calls the hook before and after
// c-note: clear_hook.
type hookfunc = (ptr void) -> void;

fn noop(arg: ptr void) -> void {
}

var hook: hookfunc = noop;

fn clear_hook() -> void {
    unsafe { // C: hook = NULL;
    hook = noop; }
}

fn main() -> i32 {
    // C: hook(NULL) / hook(arg) with arg == NULL; a bare `null` argument is
    // ISS-172 (internal E399), so the value goes through a typed local.
    var arg: ptr void = null;
    unsafe { hook(arg); }
    clear_hook();
    unsafe { hook(arg); }
    return 0;
}
