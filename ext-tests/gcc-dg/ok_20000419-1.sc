// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000419-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; a \r-escape pruning regression distilled from
// GNU libc headers (the whole macro expansion must not be erroneously
// deleted). Hand-resolving the macro chain: __REDIRECT (a, b, c) with
// name=a, proto=b, alias=c becomes `a b __asm__ (__ASMNAME ("c"))` via
// #alias; __ASMNAME ("c") becomes __ASMNAME2 (__USER_LABEL_PREFIX__, "c");
// __ASMNAME2 becomes __STRING (__USER_LABEL_PREFIX__) "c"; and __STRING
// (x) is #x. __USER_LABEL_PREFIX__ is a cpp builtin that is empty on
// Linux, so __STRING () is called with no arguments — the source of the
// two dg-bogus "used without args" notes — and the first line expands to
// `a b __asm__ ("" "c")`. The second line __ASMNAME2
// (__USER_LABEL_PREFIX__, harumph) expands to `"" harumph`. The
// placeholder identifiers a, b and harumph and the __asm__ keyword (no
// SafeC form) carry no content; the only surviving value is the string
// literal "c" — the empty "" user-label prefix concatenated with the
// stringified alias c — kept as an item-level const str named after the
// alias argument. The C file has no main, so none is added.
const c: str = "c";