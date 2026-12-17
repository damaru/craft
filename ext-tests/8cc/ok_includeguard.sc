// source: refs/8cc/test/includeguard.c
// tags: portable c99 needs-libc needs-cpp
// c-note: print("...") from the test.h driver is written as the printf
// c-note: of the same Testing text. The file exercises 8cc include
// c-note: guards purely at preprocessing time (a __8cc__-only branch
// c-note: with #error checks on __8cc_include_guard); SafeC has no
// c-note: preprocessor, so the branch is dropped and only testmain
// c-note: remains.
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing include guard ... ");;
}
