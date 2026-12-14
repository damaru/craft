// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3370.c
// tags: conformance c2y
// review: ok
// c-note: upstream is -verify for C2y case ranges (WG14 N3370): correct()
// has 12...14, empty 15...11 (made well formed as a single literal
// 15 arm: SafeC rejects a range pattern whose lower bound exceeds
// its upper bound, E300), singleton 10...10, constexpr j...k
// (100...200); incorrect() expects errors for non-constant bounds
// (i...10, 10...i), float/string bounds (1.3f..., ... "a"), duplicate
// values (10...20 then 11, then 11...14), and overflow warnings when
// converting to an unsigned-char switch type (254...256, 257...258).
// SafeC match has range patterns 0..=10 (closed), so the correct
// switch becomes match arms with literal/const ranges; there is no
// fall-through and break is the end of the arm. Every expected-error
// site is made well formed keeping its shape: non-constant bounds
// become a plain literal arm (10 / 10), float/string bounds become
// i32 literal arms (1 / 10), duplicates become distinct ranges
// (10..=20, 21, 22..=24 keeping the duplicate-value shape without
// overlap), and the uchar overflow switch becomes an i32 match on
// the widened values (254..=255 truncated, 1..=2 from 257...258 as
// c_uchar locals, noted). constexpr j/k become const i32 items.
// main is added (C has none) and checks the arms.
const J3370: i32 = 100;
const K3370: i32 = 200;
fn kind3370(i: i32) -> i32 {
    var r: i32 = 0;
    match (i) {
        12..=14 => { r = 1; }
        15 => { r = 2; }
        10..=10 => { r = 3; }
        100..=200 => { r = 4; }
        default => { r = 0; }
    }
    return r;
}
fn bad3370(i: i32) -> i32 {
    var r: i32 = 0;
    match (i) {
        10 => { r = 1; }
        1 => { r = 2; }
        default => { r = 0; }
    }
    match (i) {
        10..=20 => { r = 10; }
        21 => { r = 11; }
        22..=24 => { r = 12; }
        default => { r = 0; }
    }
    var u: c_uchar = 254;
    var v: i32 = u as i32;
    if (v != 254) { r = r; }
    match (v) {
        254..=255 => { r = 20; }
        1..=2 => { r = 21; }
        default => { r = 0; }
    }
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (kind3370(13) != 1) { bad += 1; }
    if (kind3370(10) != 3) { bad += 1; }
    if (kind3370(150) != 4) { bad += 1; }
    if (kind3370(11) != 0) { bad += 1; }
    if (J3370 != 100) { bad += 1; }
    if (K3370 != 200) { bad += 1; }
    if (bad3370(11) != 20) { bad += 1; }
    return bad;
}
