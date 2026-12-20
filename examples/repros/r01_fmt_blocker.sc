// r01_fmt_blocker.sc — minimal trigger for bug #1 (see ../BUGS.md).
//
// Any program that imports std/io.sc fails to build, because io.sc imports
// std/fmt.sc and the lowering pass cannot lower fmt.sc:
//
//   safec build examples/repros/r01_fmt_blocker.sc -o /tmp/r01
//   safec: error: E600-slice: cannot lower fmt.sc
//
// This is the smallest reproduction of the root I/O blocker.
use io = include(std/io.sc);

fn main() -> i32 {
    io.println("hello");
    return 0;
}