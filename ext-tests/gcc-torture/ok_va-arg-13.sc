// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-13.c
// tags: portable c99 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so the
// c-note: ScanfState va_list field becomes a plain i32 holding the
// c-note: sole variadic argument (1234) and dummy takes it directly;
// c-note: both the statep->ap and state.ap paths are kept, with the
// c-note: pointer field access inside unsafe.
struct ScanfState { stream: ptr void, ap: i32, nChar: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn dummy(v: i32) -> void {
    if (v != 1234) {
        abort();
    }
    return;
}
fn tst(fmt: i32, v: i32) -> void {
    var state: ScanfState = ScanfState { stream: null, ap: 0, nChar: 0 };
    var statep: ptr ScanfState = (&state) as ptr ScanfState;
    unsafe {
        (*statep).ap = v;
        dummy((*statep).ap);
    }
    state.ap = v;
    dummy(state.ap);
    return;
}
fn main() -> i32 {
    tst(456, 1234);
    exit(0);
    return 0;
}
