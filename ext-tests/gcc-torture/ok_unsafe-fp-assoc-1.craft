// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/unsafe-fp-assoc-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_expect is incidental and rewritten to its condition;
// c-note: the file-scope const double twoTo52 (0x1.0p+52) becomes a
// c-note: local f64 (item-level float consts are rejected); the
// c-note: 0x43300000u threshold is built by a u32 wrapper fn because
// c-note: c_uint literals are width-limited. Union reads are in unsafe;
// c-note: sizeof(double) becomes sizeof(f64).
extern "C" {
    fn abort() -> void;
}
fn w32(x: u32) -> c_uint {
    return x as c_uint;
}
struct HDI { hi: c_uint, lo: c_uint }
union hexdouble { i: HDI, d: f64 }
fn func(x: f64) -> void {
    var argument: hexdouble = hexdouble { d: 0.0 };
    var twoTo52: f64 = 4503599627370496.0;
    var y: f64 = 0.0;
    var z: f64 = 0.0;
    var xHead: c_uint = 0 as c_uint;
    unsafe {
        argument.d = x;
        xHead = argument.i.hi & w32(0x7fffffff);
        if (xHead < w32(0x43300000)) {
            y = (x - twoTo52) + twoTo52;
            if (y != x) {
                abort();
            }
            z = x - 0.5;
            y = (z - twoTo52) + twoTo52;
            if (y == ((x - twoTo52) + twoTo52)) {
                abort();
            }
        }
    }
    return;
}
fn main() -> i32 {
    if (sizeof(f64) == (4 as usize)) {
        return 0;
    }
    func(1.0);
    return 0;
}
