// source: refs/tinycc/tests/tests2/41_hashif.c
// tags: portable c89 needs-libc needs-cpp
// run: #include test
// run: b
// run: g
// run: i
// run: p
// run: r
// c-note: #if/#ifdef nesting resolved by hand: DEF is defined and ONE=1,
// c-note: ZERO=0, so the b/g/i/p/r branches are the live ones.
use io = cinclude("stdio.h");

fn main() -> i32 {
    io.printf("#include test\n");
    io.printf("b\n");
    io.printf("g\n");
    io.printf("i\n");
    io.printf("p\n");
    io.printf("r\n");
    return 0;
}
