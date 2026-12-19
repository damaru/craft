// q: Q70 Q148 Q33 Q40
// Hand-declared foreign functions: a variadic declaration keeps its `...`
// and gets the C default argument promotions; a hand prototype for a name no
// cinclude'd header declares is emitted by the compiler, while a function
// the cinclude'd header declares is supplied by that header (Q65).
// run: v=42 7
// run: ok
use io = cinclude("stdio.h");

// No included header declares `abs`: the emitted C carries its prototype.
unsafe fn abs(x: c_int) -> c_int;
// Hand-declared variadic foreign function.
unsafe fn dprintf(fd: c_int, fmt: ptr const c_char, ...) -> c_int;

fn main() -> i32 {
    unsafe {
        if abs(-7 as c_int) != 7 {
            return 1;
        }
        if dprintf(1 as c_int, "v=%d %d\n", 42 as c_int, 7 as c_int) <= 0 {
            return 2;
        }
    }
    unsafe {
        io.printf("ok\n");
    }
    return 0;
}
