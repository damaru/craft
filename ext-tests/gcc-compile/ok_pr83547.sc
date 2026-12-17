// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83547.c
// tags: portable c89 gcc-ext
// c-note: the GNU statement expressions are sequenced to their values
// c-note: (0); the void-valued forms ({ }) that the dg-error lines flag
// c-note: become false conditions, and those expectations are dropped.
fn foo() -> void {
    if ((0) != 0) {
    }
    if ((0) != 0) {
    }
    if (false) {
    }
    if (false) {
    }
    if (false) {
    }
}
