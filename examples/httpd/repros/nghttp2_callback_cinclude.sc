// Repro: cinclude cannot translate C function-pointer typedef parameters.
// nghttp2_session_callbacks_set_on_frame_recv_callback is untranslatable:
// E000: C declaration ... has no SafeC translation (Q65). Additionally the
// transparent union typedef nghttp2_frame is emitted as a SafeC-mangled C
// type, so hand-written callback declarations conflict with the header.
use h2 = cinclude("nghttp2/nghttp2.h");
fn main() -> i32 {
    var cbs: ptr h2.nghttp2_session_callbacks = null;
    unsafe {
        if h2.nghttp2_session_callbacks_new(^cbs as ptr ptr h2.nghttp2_session_callbacks) != 0 { return 1; }
        h2.nghttp2_session_callbacks_set_on_frame_recv_callback(cbs, null as ptr void);
        h2.nghttp2_session_callbacks_del(cbs);
    }
    return 0;
}
