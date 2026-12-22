// source: refs/tinycc/tests/tests2/134_double_to_signed.c
// tags: portable c89 needs-libc
// run: -1
// run: -1
// run: -2147483648
// run: -2147483648
// run: 10000000000000000000
// c-note: The _WIN32 alternative is dropped; the non-Windows
// c-note: (unsigned long long)1e19 cast is kept.
use io = cinclude("stdio.h");
fn main() -> i32 {
    io.printf("%d\n", (0.0 - 1.0) as i32);
    var d: f64 = 0.0 - 1.0;
    io.printf("%d\n", d as i32);
    io.printf("%d\n", (0.0 - 2147483648.0) as i32);
    d = 0.0 - 2147483648.0;
    io.printf("%d\n", d as i32);
    io.printf("%llu\n", 1e19 as c_ulonglong);
    return 0;
}
