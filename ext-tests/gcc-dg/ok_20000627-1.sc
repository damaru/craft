// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000627-1.c
// tags: portable needs-cpp
// c-note: dg-do compile; spurious-warning regression with a backslash in a
// c-note: perverse location (bug exposed by Plumhall). The source splits the
// c-note: directive keyword itself: "#def\" + newline + "ine foo bar"; cpp
// c-note: splices the line, so the directive is just "#define foo bar".
// c-note: Hand-resolved: foo expands to bar, so main returns bar.
// c-note: C's "extern int bar;" is a variable declaration, and SafeC's
// c-note: extern "C" block accepts only fn and type members (spec/grammar.md
// c-note: extern_member), so bar stays an item-level var, zero-initialized.
var bar: i32 = 0;
fn main() -> i32 {
  return bar;
}