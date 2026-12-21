// q: Q65 Q67 Q74
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// Function-pointer typedefs (including variadic callbacks), anonymous union
// typedefs, nested anonymous union fields, C callback struct literals with
// omitted null callbacks, and a forwarding function-like macro.
use cb = cinclude("cinc_cb.h");

fn on_event(ctx: ptr cb.cinc_cb_ctx, value: c_int) -> c_int {
    const _ = ctx;
    const _ = value;
    return 0;
}

fn main() -> i32 {
    var cbs: cb.cinc_callbacks = cb.cinc_callbacks { };
    cbs.on_event = on_event;
    const f: cb.cinc_event_cb = cbs.on_event;
    if f == null { return 1; }
    const l: cb.cinc_log_cb = cbs.on_log;
    if l != null { return 2; }
    var fr: cb.cinc_frame_union = cb.cinc_frame_union { i: 7 };
    const _ = fr;
    var holder: cb.cinc_anon_holder = cb.cinc_anon_holder { tag: 1 };
    const _ = holder;
    var st: cb.cinc_settings = cb.cinc_settings { limit: 9 };
    unsafe {
        const r = cb.cinc_take(on_event, 5);
        if r != 0 { return 3; }
        cb.cinc_setting_default(&st as ptr cb.struct_cinc_settings);
    }
    return 0;
}
