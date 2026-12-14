// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme-streaming-nonstreaming-vl-checks.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks streaming-mode diagnostics for __SVInt8_t (a
// VL-dependent SVE vector) passed or returned across streaming and
// non-streaming functions. SafeC has no __SVInt8_t, no streaming attributes and
// no warnings, so __SVInt8_t becomes a one-field struct (an array return type
// cannot be emitted) and every __arm_* attribute is dropped. All functions keep
// their signatures and calls; main is added for the run-mode area.
struct svint8 { x: i32 }

fn sme_streaming_with_vl_arg(a: svint8) -> void {
}

fn sme_streaming_returns_vl() -> svint8 {
    return svint8 { x: 0 };
}

fn sme_streaming_compatible_with_vl_arg(a: svint8) -> void {
}

fn sme_streaming_compatible_returns_vl() -> svint8 {
    return svint8 { x: 0 };
}

fn sme_no_streaming_with_vl_arg(a: svint8) -> void {
}

fn sme_no_streaming_returns_vl() -> svint8 {
    return svint8 { x: 0 };
}

fn sme_no_streaming_calling_streaming_with_vl_args() -> void {
    var a: svint8 = svint8 { x: 0 };
    sme_streaming_with_vl_arg(a);
}

fn sme_no_streaming_calling_streaming_with_return_vl() -> void {
    var r: svint8 = sme_streaming_returns_vl();
}

fn sme_streaming_calling_non_streaming_with_vl_args() -> void {
    var a: svint8 = svint8 { x: 0 };
    sme_no_streaming_with_vl_arg(a);
}

fn sme_streaming_calling_non_streaming_with_return_vl() -> void {
    var r: svint8 = sme_no_streaming_returns_vl();
}

fn sme_streaming_compatible_calling_streaming_with_vl_args(arg: svint8) -> void {
    sme_streaming_with_vl_arg(arg);
}

fn sme_streaming_compatible_calling_sme_streaming_return_vl() -> void {
    var r: svint8 = sme_streaming_returns_vl();
}

fn sme_streaming_compatible_calling_no_streaming_with_vl_args(arg: svint8) -> void {
    sme_no_streaming_with_vl_arg(arg);
}

fn sme_streaming_compatible_calling_no_sme_streaming_return_vl() -> void {
    var r: svint8 = sme_no_streaming_returns_vl();
}

fn sme_streaming_calling_streaming_with_vl_args(a: svint8) -> void {
    sme_streaming_with_vl_arg(a);
}

fn sme_streaming_calling_streaming_with_return_vl() -> void {
    var r: svint8 = sme_streaming_returns_vl();
}

fn sme_streaming_calling_streaming_compatible_with_vl_args(a: svint8) -> void {
    sme_streaming_compatible_with_vl_arg(a);
}

fn sme_streaming_calling_streaming_compatible_with_return_vl() -> void {
    var r: svint8 = sme_streaming_compatible_returns_vl();
}

fn sme_no_streaming_calling_streaming_compatible_with_vl_args() -> void {
    var a: svint8 = svint8 { x: 0 };
    sme_streaming_compatible_with_vl_arg(a);
}

fn sme_no_streaming_calling_streaming_compatible_with_return_vl() -> void {
    var r: svint8 = sme_streaming_compatible_returns_vl();
}

fn sme_no_streaming_calling_non_streaming_with_vl_args() -> void {
    var a: svint8 = svint8 { x: 0 };
    sme_no_streaming_with_vl_arg(a);
}

fn sme_no_streaming_calling_non_streaming_with_return_vl() -> void {
    var r: svint8 = sme_no_streaming_returns_vl();
}

fn sme_streaming_compatible_calling_streaming_compatible_with_vl_args(arg: svint8) -> void {
    sme_streaming_compatible_with_vl_arg(arg);
}

fn sme_streaming_compatible_calling_streaming_compatible_with_return_vl() -> void {
    var r: svint8 = sme_streaming_compatible_returns_vl();
}

fn main() -> i32 {
    return 0;
}
