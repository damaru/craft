// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080117-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous nested struct is named GSLine; static const
// c-note: gstate_initial becomes a var global read inside unsafe.
struct GSLine {
    half_width: i32,
    cap: i32,
    miter_limit: f32,
}
struct GsState {
    line_params: GSLine,
}
var gstate_initial: GsState = GsState { line_params: GSLine { half_width: 1, cap: 0, miter_limit: 0.0 } };
extern "C" {
    fn abort() -> void;
}
fn gstate_path_memory(pgs: ptr GsState) -> void {
    var pp: ptr GsState = pgs;
    unsafe {
        *pp = gstate_initial;
    }
}
fn gs_state_update_overprint() -> i32 {
    unsafe {
        return gstate_initial.line_params.half_width;
    }
}
fn main() -> i32 {
    if (gs_state_update_overprint() != 1) {
        abort();
    }
    return 0;
}
