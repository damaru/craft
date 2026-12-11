// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c2y-delimited-escape-seq-2.c
// tags: portable needs-cpp
// c-note: the C file is only "#include ../../c-c++-common/cpp/delimited-escape-seq-2.c"
// (hand-expanded here): P2290R3 delimited UCNs in identifiers and a function
// name under -std=c2y -pedantic-errors. SafeC has no UCNs, so jalapeno and
// cafe are spelled plainly; \u00F1 in the definition and \u00e9 in the call
// resolve to the identifiers below. C's test() becomes run_case() ("test"
// is a SafeC keyword) and main() is added (the C file is compile-only).
var jalapeno: i32 = 42;
fn cafe() -> i32 {
    return jalapeno;
}
fn run_case() -> i32 {
    return cafe();
}
fn main() -> i32 {
    return run_case();
}
