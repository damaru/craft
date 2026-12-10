// q: Q199
// M3's prelude fixture (plan B03): the M2 skeleton (compiler/prelude/core.sc,
// loaded automatically) plus only what M3's tests need and the skeleton still
// lacks — the integer-method intrinsics (the index/slice requirements are
// declared in compiler/prelude/reqs.sc since B02).  M4 replaces this with the real prelude/*.sc files, so nothing
// here is normative.
//
// Not a test itself: the runner discovers area directories only, so tests
// include this file.  Names already in the prelude must not be redeclared.

// Integer-method intrinsics: real bodies are M4's, but the typer must see
// signatures it can call.
pub fn checked_add(a: i32, b: i32) -> Option(i32) { return Option.None; }
pub fn checked_sub(a: i32, b: i32) -> Option(i32) { return Option.None; }
pub fn checked_mul(a: i32, b: i32) -> Option(i32) { return Option.None; }
pub fn wrapping_add(a: i32, b: i32) -> i32 { return a; }
pub fn wrapping_sub(a: i32, b: i32) -> i32 { return a; }
pub fn wrapping_mul(a: i32, b: i32) -> i32 { return a; }
pub fn saturating_add(a: i32, b: i32) -> i32 { return a; }
pub fn saturating_sub(a: i32, b: i32) -> i32 { return a; }
pub fn count_ones(v: u32) -> u32 { return 0; }
pub fn count_zeros(v: u32) -> u32 { return 0; }
