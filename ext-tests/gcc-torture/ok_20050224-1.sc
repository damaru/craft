// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050224-1.c
// tags: portable c89 needs-libc
// c-note: the unsigned long literals above i32 range are built from
// c-note: 16-bit chunks shifted in u64 and cast to c_ulong; globals
// c-note: a-f are renamed ga-gf. sizeof(unsigned long) becomes
// c-note: sizeof(c_ulong). Global reads in main are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var ga: c_ulong = ((0xc000 as u64) << 16) as c_ulong;
var gb: c_ulong = ((0xd000 as u64) << 16) as c_ulong;
var gc: c_ulong = (((0xc01b as u64) << 16) | (0xb958 as u64)) as c_ulong;
var gd: c_ulong = (((0xc026 as u64) << 16) | (0x4000 as u64)) as c_ulong;
var ge: c_ulong = (((0xc028 as u64) << 16) | (0x8000 as u64)) as c_ulong;
var gf: c_ulong = (((0xc02d as u64) << 16) | (0x4378 as u64)) as c_ulong;
fn foo(x: i32, y: i32, z: i32) -> void {
    if (x != 245 || y != 36 || z != 444) {
        abort();
    }
}
fn main() -> i32 {
    var g: c_ulong = 0;
    var h: i32 = 0;
    var ii: i32 = 0;
    var j: i32 = 0;
    if (sizeof(c_ulong) < 4) {
        return 0;
    }
    unsafe {
        g = ga;
        while (g < gb) {
            if (g < gc) {
                h += 1;
            } else if (g >= gd && g < ge) {
                j += 1;
            } else if (g < gf) {
                ii += 1;
            }
            g += (0x1000 as c_ulong);
        }
    }
    foo(ii, j, h);
    return 0;
}
