// source: refs/tinycc/tests/tests2/72_long_long_constant.c
// tags: portable c89 needs-libc
// run: long long constant test ok.
// c-note: -2147483648LL is composed as 0-2147483647-1 in c_longlong
// c-note: (literals past i32 max are E313 even when cast, TI-06).
use io = cinclude("stdio.h");

fn main() -> i32 {
    var res: c_longlong = 0;
    var lo: c_longlong = (0 as c_longlong) - 2147483647 - 1;
    if (res < lo) {
        io.printf("Error: 0 < -2147483648\n");
        return 1;
    } else if ((2147483647 as c_longlong) < res) {
        io.printf("Error: 2147483647 < 0\n");
        return 2;
    } else {
        io.printf("long long constant test ok.\n");
    }
    return 0;
}
