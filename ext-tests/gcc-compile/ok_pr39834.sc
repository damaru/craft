// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39834.c
// tags: portable c89
// c-note: quit_mined/bottom_line are declared in an extern block.
// c-note: the dg -Winline option line is dropped. Enum members are
// c-note: qualified as FLAG.True.
extern "C" {
    fn quit_mined() -> void;
    fn bottom_line() -> void;
}
enum FLAG {
    False,
    True
}
fn nextfile(exitiflast: FLAG) -> void {
    if (exitiflast == FLAG.True) {
        quit_mined();
    } else {
        bottom_line();
    }
    nextfile(FLAG.True);
}
