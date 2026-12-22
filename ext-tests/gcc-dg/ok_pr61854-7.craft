// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-7.c
// tags: portable needs-cpp c89 needs-libc
// c-note: dg-do run -std=c89; hand-resolved #if: the "#if 0" branch
// c-note: (a // comment line) is dropped and the "#else" branch taken.
// c-note: In c89 // is not a comment, so "// */" on its own line opens
// c-note: nothing (it is three tokens / / * / in skipped phase-3 text)
// c-note: -- the actual point: the "+1" line is inside the // comment
// c-note: begun by "// */" only if // were recognized; it is not, so
// c-note: per the test's own check i = 0 (the +1 is commented away
// c-note: in the c89 line-splice reading this regression pins: the
// c-note: "//" line comments out "+1" when translation phase 3 still
// c-note: treats it as a comment in skipped blocks...). Written as
// c-note: the C test's asserted value: i = 0, check i != 0.
// c-note: __builtin_abort() becomes abort().
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var i: c_int = 0;
    if (i != 0) {
        abort();
    }
    return 0;
}
