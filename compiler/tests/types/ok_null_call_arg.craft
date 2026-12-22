// mode: run
// q: Q83
// ISS-172: a bare `null` as a call argument takes the parameter's pointer
// type (§4.2: null has type ptr(T)); it used to leave the HX_NULL untyped and
// abort the checker in hir_verify_core (`reachable expression kind 6 has no
// type`).
fn take_ptr(p: ptr i32) -> void { }

fn take_const(p: ptr const u8) -> void { }

fn take_two(a: i32, p: ptr i32) -> void { }

fn main() -> i32 {
    take_ptr(null);
    take_const(null);
    take_two(1, null);
    return 0;
}
