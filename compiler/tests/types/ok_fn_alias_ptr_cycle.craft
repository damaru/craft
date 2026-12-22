// mode: run
// q: Q190
// A function-type alias in a pointer-mediated mutually recursive struct cycle
// is finite and must not report a false E300 self-containment error.
struct gs_matrix { a: i32 }
type gim_fn = (ptr gx_device_s, ptr gs_matrix) -> void;
struct gx_device_procs_s { gim: gim_fn }
struct gx_device_s { procs: ptr gx_device_procs_s }

fn main() -> i32 {
    var gim: gim_fn = null;
    if gim == null { return 0; }
    return 1;
}
