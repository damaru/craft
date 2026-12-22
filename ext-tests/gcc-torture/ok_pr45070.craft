// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr45070.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed attribute on a single c_ushort field does not
// c-note: change its layout and is dropped; struct source is Source;
// c-note: field accesses go through a local copy of the pointer
// c-note: parameter inside unsafe; 0xffff is (0 - 1) as c_ushort.
struct PackedUshort { ucs: c_ushort }
struct Source { pos: i32, length: i32, flag: i32 }
extern "C" {
    fn abort() -> void;
}
fn fetch(p: ptr Source) -> void {
    var fp: ptr Source = p;
    unsafe {
        (*fp).length = 128;
    }
}
fn next(p: ptr Source) -> PackedUshort {
    var np: ptr Source = p;
    var rv: PackedUshort = PackedUshort { ucs: 0 };
    unsafe {
        if ((*np).pos >= (*np).length) {
            if ((*np).flag != 0) {
                (*np).flag = 0;
                fetch(np);
                return next(np);
            }
            (*np).flag = 1;
            rv.ucs = (0 - 1) as c_ushort;
            return rv;
        }
        rv.ucs = 0;
        return rv;
    }
}
fn main() -> i32 {
    var s: Source = Source { pos: 0, length: 0, flag: 0 };
    for (var i: i32 = 0; i < 16; i += 1) {
        var rv: PackedUshort = next((&s) as ptr Source);
        if (i == 0 && rv.ucs != ((0 - 1) as c_ushort)) {
            abort();
        }
        if (i > 0 && rv.ucs != (0 as c_ushort)) {
            abort();
        }
    }
    return 0;
}
