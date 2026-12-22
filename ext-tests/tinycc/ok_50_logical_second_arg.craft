// source: refs/tinycc/tests/tests2/50_logical_second_arg.c
// tags: portable c89 needs-libc
// run: fred
// run: 0
// run: fred
// run: joe
// run: 1
// run: joe
// run: fred
// run: 0
// run: joe
// run: 1
// run: fred
// run: 0
// run: fred
// run: joe
// run: 1
// run: joe
// run: fred
// run: 0
// run: joe
// run: 1
// c-note: C &&/|| on int results become != 0 bool operands, cast back
// c-note: with as i32 for printf; short-circuiting is preserved.
use io = cinclude("stdio.h");

fn fred() -> i32 {
    io.printf("fred\n");
    return 0;
}
fn joe() -> i32 {
    io.printf("joe\n");
    return 1;
}
fn main() -> i32 {
    io.printf("%d\n", ((fred() != 0) && (joe() != 0)) as i32);
    io.printf("%d\n", ((fred() != 0) || (joe() != 0)) as i32);
    io.printf("%d\n", ((joe() != 0) && (fred() != 0)) as i32);
    io.printf("%d\n", ((joe() != 0) || (fred() != 0)) as i32);
    io.printf("%d\n", ((fred() != 0) && ((1 + joe()) != 0)) as i32);
    io.printf("%d\n", ((fred() != 0) || ((0 + joe()) != 0)) as i32);
    io.printf("%d\n", ((joe() != 0) && ((0 + fred()) != 0)) as i32);
    io.printf("%d\n", ((joe() != 0) || ((1 + fred()) != 0)) as i32);
    return 0;
}
