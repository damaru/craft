// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr71550.c
// tags: portable c89 needs-libc
// c-note: exit is declared in extern "C" and __builtin_printf
// c-note: maps to io.printf from cinclude stdio.h; the
// c-note: uninitialised local i is zero-initialised; *e is read
// c-note: inside unsafe as in C.
use io = cinclude("stdio.h");
extern "C" {
    fn exit(status: c_int) -> void;
}
var a: i32 = 3;
var b: i32 = 0;
var c: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var d: c_uint = 0;
var e: ptr c_char = null;
fn main() -> i32 {
    unsafe {
        while (a != 0) {
            var i1: i32 = 0;
            if (h != 0 && i1 != 0) {
                var rr: c_int = io.printf("%d%d", c as c_int, f as c_int);
            }
            i1 = 0;
            var j: i32 = 0;
            while (j < 2) {
                if (g != 0) {
                    while (d < (10 as c_uint)) {
                        b = ((*e) as i32);
                        d += 1;
                    }
                }
                j += 1;
            }
            i1 = 0;
            while (i1 < 1) {
                i1 += 1;
            }
            a -= 1;
        }
        exit(0);
        return 0;
    }
}
