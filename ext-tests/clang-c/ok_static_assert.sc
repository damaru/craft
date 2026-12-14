// source: refs/rust/src/llvm-project/clang/test/Parser/static_assert.c
// tags: parser c17 c99
// review: ok
// c-note: upstream is a Parser -verify file over _Static_assert /
// static_assert spellings across std modes: TEST_SPELLING-only
// `static_assert(1,"")` parsed as a function declarator in C17
// (expected-errors), `_Static_assert(1,"")` C11-extension pedantic
// warnings, and `_Static_assert(1)` with no message (C23-extension
// warnings, default-supported in C2x/C++17). SafeC has no
// _Static_assert / static_assert form at all, so both assertions
// become well-formed runtime checks in main (added; C has none): the
// C++-spelling row becomes a plain fn stub `static_assert_stub` shape
// noted here (its declarator-error form cannot be kept well formed),
// the with-message assert becomes `if (1 != 1) bad+=1`, and the
// no-message assert becomes the same check with the message dropped.
// Pure diagnostic-mode matrix (warnings per -std) has no SafeC
// equivalent and is dropped; tags record c17/c99.
fn static_assert_stub(x: i32) -> i32 { return x; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (static_assert_stub(1) != 1) { bad += 1; }
    if (1 != 1) { bad += 1; }
    if (1 != 1) { bad += 1; }
    return bad;
}
