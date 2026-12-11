// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/extratokens.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -Wno-deprecated; the test checks that every
// c-note: directive that forbids excess tokens warns on trailing junk
// c-note: (#ifdef/#ifndef/#else/#endif/#undef/#assert/#unassert/
// c-note: #include/#ident, the line directive, and the system-header
// c-note: exemption). SafeC has no preprocessor or directives at all,
// c-note: and the file contains no translatable code, so nothing
// c-note: remains beyond the empty main.
fn main() -> i32 {
    return 0;
}
