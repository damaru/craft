// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme-intrinsics/acle_sme_target.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that SME intrinsics are usable from functions that
// carry the right target and streaming attributes, with one error from the
// non-streaming `undefined`. SafeC has no target attributes, no streaming
// mode, no SVE vectors and no <arm_sme.h>, so svbool_t becomes i32, void*
// becomes usize (a ptr locally/parametrically is not the point here), and each
// intrinsic is a stub with the same operand list. The target/streaming
// attributes are dropped and `undefined` keeps the call upstream rejects. main
// is added for the run-mode area.
fn svld1_hor_za8(tile: i32, off: i32, pg: i32, ptr: usize) -> void {}

fn svld1_hor_vnum_za32(tile: i32, off: i32, pg: i32, ptr: usize, vnum: i32) -> void {}

fn svst1_ver_za16(tile: i32, off: i32, pg: i32, ptr: usize) -> void {}

fn svst1_ver_vnum_za64(tile: i32, off: i32, pg: i32, ptr: usize, vnum: i32) -> void {}

fn test_sme(pg: i32, ptr: usize) -> void {
    svld1_hor_za8(0, 0, pg, ptr);
}

fn test_arch_sme(pg: i32, ptr: usize) -> void {
    svld1_hor_vnum_za32(0, 0, pg, ptr, 0);
}

fn test_plus_sme(pg: i32, ptr: usize) -> void {
    svst1_ver_za16(0, 0, pg, ptr);
}

fn undefined(pg: i32, ptr: usize) -> void {
    svst1_ver_vnum_za64(0, 0, pg, ptr, 0);
}

fn main() -> i32 {
    test_sme(0, 0);
    test_arch_sme(0, 0);
    test_plus_sme(0, 0);
    undefined(0, 0);
    return 0;
}
