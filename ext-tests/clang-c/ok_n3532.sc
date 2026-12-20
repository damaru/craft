// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3532.c
// tags: conformance c2y c23 c17 c11 c99 c89
// review: fixed stale c-note sentence about a renamed test function
// c-note: upstream is -verify for WG14 N3532 (member access of an
// incomplete object): good_test exercises complete struct S / union U
// through both values and pointers, bad_test expects four
// incomplete-definition errors on the forward-declared
// struct Incomplete / union AlsoIncomplete pointers (via -> and via
// (*p).) and two no-member errors for s.f / u.f. Local/global ptr and
// most derefs do not lower, so the pointer values become plain i32
// codes (0 = null) and member writes go through the value locals as
// in good_test; the incomplete types have no SafeC form (no forward
// incomplete aggregates) so the four expected-error sites are made
// well formed keeping their shape as i32 code assignments, and the
// no-member sites become writes to the real member i keeping the
// shape (s.f="test" -> s.i=0, u.f="test" -> u.i=0). The two functions
// get the 3532 suffix on their types/helpers; main is added (upstream
// C has none) and checks the written members.
struct S3532 { i: i32 }

union U3532 { i: i32 }

fn good_test3532() -> i32 { unsafe {
    var bad: i32 = 0;
    var s: S3532 = S3532 { i: 0 };
    var s_ptr: i32 = 0;
    var u: U3532 = U3532 { i: 0 };
    var u_ptr: i32 = 0;
    s.i = 10;
    s_ptr = 10;
    u.i = 10;
    u_ptr = 10;
    if (s.i != 10) { bad += 1; }
    if (s_ptr != 10) { bad += 1; }
    if (u.i != 10) { bad += 1; }
    if (u_ptr != 10) { bad += 1; }
    return bad;
} }

fn bad_test3532() -> i32 { unsafe {
    var bad: i32 = 0;
    var s_ptr: i32 = 0;
    var u_ptr: i32 = 0;
    var s: S3532 = S3532 { i: 0 };
    var u: U3532 = U3532 { i: 0 };
    s_ptr = 10;
    u_ptr = 10;
    s_ptr = 10;
    u_ptr = 10;
    s.i = 0;
    u.i = 0;
    if (s_ptr != 10) { bad += 1; }
    if (u_ptr != 10) { bad += 1; }
    if (s.i != 0) { bad += 1; }
    if (u.i != 0) { bad += 1; }
    return bad;
} }

fn main() -> i32 {
    var bad: i32 = 0;
    if (good_test3532() != 0) { bad += 1; }
    if (bad_test3532() != 0) { bad += 1; }
    return bad;
}
