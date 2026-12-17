// source: refs/tinycc/tests/tests2/51_static.c
// tags: portable c89 needs-libc
// run: 1234
// run: 4567
// run: 4568
// run: 4569
// run: 4570
// run: 1234
// run: 8901
// run: 2345
// c-note: file-scope statics become var globals at item level; the
// c-note: function-local static in henry becomes the henry_fred global
// c-note: (SafeC has no static locals), accessed inside unsafe.
use io = cinclude("stdio.h");

var fred_g: i32 = 1234;
var joe_g: i32 = 0;
var henry_fred: i32 = 4567;
fn henry() -> void {
    unsafe {
        io.printf("%d\n", henry_fred);
        henry_fred += 1;
    }
}
fn main() -> i32 {
    unsafe { io.printf("%d\n", fred_g); }
    henry();
    henry();
    henry();
    henry();
    unsafe { io.printf("%d\n", fred_g); }
    unsafe { fred_g = 8901; }
    unsafe { joe_g = 2345; }
    unsafe { io.printf("%d\n", fred_g); }
    unsafe { io.printf("%d\n", joe_g); }
    return 0;
}
