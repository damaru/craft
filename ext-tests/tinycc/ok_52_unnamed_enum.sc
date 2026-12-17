// source: refs/tinycc/tests/tests2/52_unnamed_enum.c
// tags: portable c89 needs-libc
// run: a=0
// run: b=1
// run: c=2
// run: e=0
// run: f=1
// run: g=2
// run: i=0
// run: j=1
// run: k=2
// c-note: enumerators are qualified (fred.a etc); the anonymous enums
// c-note: get the names anon_e/anon_i. Values print as i32.
use io = cinclude("stdio.h");

enum fred { a, b, c }
enum anon_e { e, f, g }
enum anon_i { i, j, k }
fn main() -> i32 {
    io.printf("a=%d\n", fred.a as i32);
    io.printf("b=%d\n", fred.b as i32);
    io.printf("c=%d\n", fred.c as i32);
    var d: fred = fred.a;
    if ((d as i32) < 0) {
        io.printf("never\n");
    }
    io.printf("e=%d\n", anon_e.e as i32);
    io.printf("f=%d\n", anon_e.f as i32);
    io.printf("g=%d\n", anon_e.g as i32);
    io.printf("i=%d\n", anon_i.i as i32);
    io.printf("j=%d\n", anon_i.j as i32);
    io.printf("k=%d\n", anon_i.k as i32);
    return 0;
}
