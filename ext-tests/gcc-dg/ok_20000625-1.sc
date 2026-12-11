// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000625-1.c
// tags: portable needs-cpp
// c-note: dg-do compile; paste corner case distilled from glibc syscall stubs.
// c-note: ENTRY(name) is name##:, so ENTRY(socket) expands to "socket##:"; with
// c-note: #define socket bind, "socket" pastes to the label "bind:".
// c-note: "goto socket" also resolves to "goto bind"; since the label sits on
// c-note: the ENTRY line and "return 0;" follows it, the goto targets the
// c-note: statement right before "return 0;" and skips nothing.
// c-note: SafeC has no labels/goto, so main reduces to just "return 0;".
fn main() -> i32 {
  return 0;
}