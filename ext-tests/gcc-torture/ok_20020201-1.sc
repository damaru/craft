// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020201-1.c
// tags: portable c89 needs-libc
// c-note: unsigned char/short promote to int in C division and modulus, so
// c-note: both operands are widened to i32 then narrowed back with as; larger
// c-note: types divide in their own unsigned type.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const cx: c_uchar = 7 as c_uchar;
const sx: c_ushort = 14 as c_ushort;
const ix: c_uint = 21 as c_uint;
const lx: c_ulong = 28 as c_ulong;
const Lx: c_ulonglong = 35 as c_ulonglong;

fn main() -> i32 {
    var cy: c_uchar = 0 as c_uchar;
    var sy: c_ushort = 0 as c_ushort;
    var iy: c_uint = 0 as c_uint;
    var ly: c_ulong = 0 as c_ulong;
    var Ly: c_ulonglong = 0 as c_ulonglong;
    cy = ((cx as i32) / 6) as c_uchar; if cy != (1 as c_uchar) { abort(); }
    cy = ((cx as i32) % 6) as c_uchar; if cy != (1 as c_uchar) { abort(); }
    sy = ((sx as i32) / 6) as c_ushort; if sy != (2 as c_ushort) { abort(); }
    sy = ((sx as i32) % 6) as c_ushort; if sy != (2 as c_ushort) { abort(); }
    iy = ix / (6 as c_uint); if iy != (3 as c_uint) { abort(); }
    iy = ix % (6 as c_uint); if iy != (3 as c_uint) { abort(); }
    ly = lx / (6 as c_ulong); if ly != (4 as c_ulong) { abort(); }
    ly = lx % (6 as c_ulong); if ly != (4 as c_ulong) { abort(); }
    Ly = Lx / (6 as c_ulonglong); if Ly != (5 as c_ulonglong) { abort(); }
    Ly = Lx % (6 as c_ulonglong); if Ly != (5 as c_ulonglong) { abort(); }
    exit(0);
    return 0;
}
