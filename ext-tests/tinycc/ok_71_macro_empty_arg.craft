// source: refs/tinycc/tests/tests2/71_macro_empty_arg.c
// tags: portable c89 needs-libc needs-cpp
// run: 17
// c-note: empty macro arguments expand to nothing: the argument is
// c-note: 1+2 + 2*7 (the T(+,,) term is a lone unary plus).
use io = cinclude("stdio.h");

fn main() -> i32 {
    io.printf("%d", 1 + 2 + 2 * 7);
    return 0;
}
