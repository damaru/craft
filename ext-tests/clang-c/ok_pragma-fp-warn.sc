// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-fp-warn.c
// tags: parser
// review: fixed E401: the three written descriptor globals stay `var`, each write and read is statement-form `unsafe`
// c-note: upstream is -verify syntax-only in six configurations: on wasm32 and
// thumbv7 (without EXPOK) `#pragma float_control(precise, on)`,
// `#pragma STDC FENV_ACCESS OFF` and `#pragma STDC FENV_ROUND FE_DOWNWARD` are
// all expected-warnings (not supported on this target - ignored), while the
// EXPOK configurations (aarch64/x86_64/systemz/powerpc) expect no diagnostics.
// SafeC has no preprocessor pragmas, no float_control and no target triples,
// so all three pragmas are dropped. To keep the file well formed and runnable
// the three pragma settings become i32 descriptors recorded by a setter
// (float_control precise=1, fenv_access off=0, fenv_round FE_DOWNWARD), and
// main is added for run mode (upstream has no program) asserting the settings
// take the values the pragmas name. The three descriptor globals are
// written, so they stay `var` and each write/read is statement-form
// `unsafe` (ISS-173).
var float_control_precise: i32 = 0;

var fenv_access: i32 = 0;

var fenv_round: i32 = 0;

fn set_float_control() -> i32 {
    unsafe { float_control_precise = 1; }
    unsafe { return float_control_precise; }
}

fn set_fenv_access_off() -> i32 {
    unsafe { fenv_access = 0; }
    unsafe { return fenv_access; }
}

fn set_fenv_round_downward() -> i32 {
    unsafe { fenv_round = 1; }
    unsafe { return fenv_round; }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (set_float_control() != 1) { bad += 1; }
    if (set_fenv_access_off() != 0) { bad += 1; }
    if (set_fenv_round_downward() != 1) { bad += 1; }
    return bad;
}
