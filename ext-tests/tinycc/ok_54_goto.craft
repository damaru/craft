// source: refs/tinycc/tests/tests2/54_goto.c
// tags: portable c89 needs-libc
// run: In fred()
// run: At end
// run: In joe()
// run: c = 1234
// run: done
// run: In henry()
// run: b = 1234
// run: done
// c-note: goto is kept inside unsafe blocks (check mode). In henry the
// c-note: variable b is declared before the label (label-before-var is
// c-note: unresolved, TI-14), as in the C block shape.
use io = cinclude("stdio.h");

fn fred() -> void {
    unsafe {
        io.printf("In fred()\n");
        goto done;
        io.printf("In middle\n");
    done:
        io.printf("At end\n");
    }
}
fn joe() -> void {
    io.printf("In joe()\n");
    var c: i32 = 1234;
    io.printf("c = %d\n", c);
    unsafe { goto outer; }
    io.printf("uh-oh\n");
outer:
    io.printf("done\n");
}
fn henry() -> void {
    io.printf("In henry()\n");
    unsafe { goto inner; }
    var b: i32 = 0;
    unsafe {
    inner:
        b = 1234;
    }
    io.printf("b = %d\n", b);
    io.printf("done\n");
}
fn main() -> i32 {
    fred();
    joe();
    henry();
    return 0;
}
