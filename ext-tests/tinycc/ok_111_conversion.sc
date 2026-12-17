// source: refs/tinycc/tests/tests2/111_conversion.c
// tags: portable c89 needs-libc
// run: 42
// run: 1234567890
// c-note: long double has no SafeC spelling and maps to f64.
// c-note: Union field reads/writes are inside unsafe; the
// c-note: (unsigned int) cast in conv is spelled with as casts.
use io = cinclude("stdio.h");
union u { ul: c_ulong, ld: f64 }
fn conv(var p: ptr u) -> void {
    unsafe {
        (*p).ul = (((*p).ld as c_uint) as c_ulong);
    }
}
fn main() -> i32 {
    var v: u = u { ul: 0 as c_ulong };
    var d: f64 = 1234567890.0;
    unsafe {
        v.ld = 42.0;
    }
    conv((&v) as ptr u);
    unsafe {
        io.printf("%lu\n", v.ul);
        io.printf("%llu\n", d as c_ulonglong);
    }
    return 0;
}
