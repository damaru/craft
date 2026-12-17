// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr52760.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) annotation is dropped;
// c-note: field swaps go through i32 expressions converted back to
// c-note: c_ushort, with explicit parentheses around each bitwise op;
// c-note: __builtin_abort becomes abort.
struct T_s { a: c_ushort, b: c_ushort, c: c_ushort, d: c_ushort }
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: ptr T_s) -> void {
    unsafe {
        for (var i: i32 = 0; i < x; i += 1) {
            y[i as usize].a = (((0x00ff) & ((y[i as usize].a as i32) >> 8)) | ((0xff00) & ((y[i as usize].a as i32) << 8))) as c_ushort;
            y[i as usize].b = (((0x00ff) & ((y[i as usize].b as i32) >> 8)) | ((0xff00) & ((y[i as usize].b as i32) << 8))) as c_ushort;
            y[i as usize].c = (((0x00ff) & ((y[i as usize].c as i32) >> 8)) | ((0xff00) & ((y[i as usize].c as i32) << 8))) as c_ushort;
            y[i as usize].d = (((0x00ff) & ((y[i as usize].d as i32) >> 8)) | ((0xff00) & ((y[i as usize].d as i32) << 8))) as c_ushort;
        }
    }
}
fn main() -> i32 {
    var t: T_s = T_s { a: (0x0001 as i32) as c_ushort, b: (0x0203 as i32) as c_ushort, c: (0x0405 as i32) as c_ushort, d: (0x0607 as i32) as c_ushort };
    foo(1, (&t) as ptr T_s);
    if (t.a != ((0x0100 as i32) as c_ushort) || t.b != ((0x0302 as i32) as c_ushort) || t.c != ((0x0504 as i32) as c_ushort) || t.d != ((0x0706 as i32) as c_ushort)) {
        abort();
    }
    return 0;
}
