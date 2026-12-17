// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000528-1.c
// tags: portable c89 needs-libc
// c-note: (unsigned long)-2 is written (0 as c_ulong) - 2 because a
// c-note: negative literal does not fit an unsigned C type; likewise
// c-note: (unsigned short)-2. l and s stay var globals, so their accesses
// c-note: in main are inside unsafe; t is initialized 0.
var l: c_ulong = (0 as c_ulong) - (2 as c_ulong);
var s: c_ushort = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var t: c_long = 0;
    unsafe {
        t = l as c_long;
        s = t as c_ushort;
        if (s != ((0 as c_ushort) - (2 as c_ushort))) {
            abort();
        }
        exit(0);
    }
    return 0;
}
