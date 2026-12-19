// flags: -I tests/lib -I compiler/tests/lib
// expect: E407 line 18 col 15
// q: Q157
// errors.md §5: cannot share-borrow an interior-mutable local in a function
// that calls setjmp.
use sj = include(std/setjmp.sc);

struct Cell { v: i32 }

fn touch(c: ref(Cell), jb: &sj.JmpBuf) -> void {
    unsafe { sj.longjmp(jb, 1); }
}

fn bad_cell() -> i32 {
    var jb: sj.JmpBuf;
    var c: Cell = Cell { v: 0 };
    if unsafe { sj.setjmp(^jb) } == 0 {
        touch(&c, &jb);
    }
    return c.v;
}

fn main() -> i32 {
    return 0;
}
