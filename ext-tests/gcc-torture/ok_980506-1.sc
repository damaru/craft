// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980506-1.c
// tags: portable c89 needs-libc
// c-note: K&R register parameter normalized to a typed var parameter;
// c-note: the goto blah/foo loop and the field write through p stay in
// c-note: unsafe with their labels.
struct decision {
    enforce_mode: c_char,
    next: ptr decision,
}
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn clear_modes(var p: ptr decision) -> void {
    unsafe {
        goto blah;
    foo:
        (*p).enforce_mode = 0 as c_char;
    blah:
        if (p != null) {
            goto foo;
        }
    }
}
fn main() -> i32 {
    var p: ptr decision = null;
    clear_modes(p);
    exit(0);
    return 0;
}
