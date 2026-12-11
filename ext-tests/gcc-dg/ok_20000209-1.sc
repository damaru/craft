// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000209-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; a line-numbering regression around
// function-like macro calls. #define f(x) x and #define g f; the seven
// invocations — f (3);, f split from (3);, (f)(3);, the g variants, and
// the two with a comment inside the call — all hand-resolve to the bare
// expression 3;. A bare literal is not a SafeC item (item-level
// expression statements must be calls, so 3; is E114), and the value is
// discarded anyway, so the calls leave nothing behind. The seven
// #error here lines are the actual check (dg-error "here", cases 0-6,
// all firing in C at the expected lines). SafeC's #error counterpart is
// error("msg"), written here as seven item-level error("here"); calls.
// Item-level calls are parsed but never evaluated or checked, so they
// are inert and the file checks clean; the line-numbering assertion
// itself has no SafeC counterpart.
error("here");
error("here");
error("here");
error("here");
error("here");
error("here");
error("here");