// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20170401-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((packed)) on the single-field packed_ushort is
// c-note: dropped (one c_ushort field, no padding to remove); other
// c-note: __attribute__((noinline)) dropped; p-> field accesses and the
// c-note: var global flag are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct PackedUshort { ucs: c_ushort }
struct Source { pos: i32, length: i32 }
var flag: i32 = 0;
fn fetch(p: ptr Source) -> void {
    unsafe {
        (*p).length = 128;
    }
}
fn next(p: ptr Source) -> PackedUshort {
    unsafe {
        var rv: PackedUshort = PackedUshort { ucs: 0 };
        if ((*p).pos >= (*p).length) {
            if (flag != 0) {
                flag = 0;
                fetch(p);
                return next(p);
            }
            flag = 1;
            rv.ucs = 0xffff;
            return rv;
        }
        rv.ucs = 0;
        return rv;
    }
}
fn main() -> i32 {
    var s: Source = Source { pos: 0, length: 0 };
    unsafe {
        flag = 0;
    }
    for (var i2: i32 = 0; i2 < 16; i2 += 1) {
        var rv: PackedUshort = next((&s) as ptr Source);
        if (((i2 == 0) && (rv.ucs != 0xffff)) || ((i2 > 0) && (rv.ucs != 0))) {
            abort();
        }
    }
    return 0;
}
