// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080719-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: u32 alias becomes utab = c_ulonglong and tables are [N]c_ulonglong
// c-note: consts (literals above i32 range are rejected in c_uint context).
// c-note: The dead if (0) return &deadfish branch and deadfish are dropped.
// c-note: __builtin_abort becomes abort; switch becomes match.
type utab = c_ulonglong;
const cfb_tab8_be: [16]c_ulonglong = [0x00000000, 0x000000ff, 0x0000ff00, 0x0000ffff, 0x00ff0000, 0x00ff00ff, 0x00ffff00, 0x00ffffff, 0xff000000, 0xff0000ff, 0xff00ff00, 0xff00ffff, 0xffff0000, 0xffff00ff, 0xffffff00, 0xffffffff];
const cfb_tab8_le: [16]c_ulonglong = [0x00000000, 0xff000000, 0x00ff0000, 0xffff0000, 0x0000ff00, 0xff00ff00, 0x00ffff00, 0xffffff00, 0x000000ff, 0xff0000ff, 0x00ff00ff, 0xffff00ff, 0x0000ffff, 0xff00ffff, 0x00ffffff, 0xffffffff];
const cfb_tab16_be: [4]c_ulonglong = [0x00000000, 0x0000ffff, 0xffff0000, 0xffffffff];
const cfb_tab16_le: [4]c_ulonglong = [0x00000000, 0xffff0000, 0x0000ffff, 0xffffffff];
const cfb_tab32: [2]c_ulonglong = [0x00000000, 0xffffffff];
extern "C" {
    fn abort() -> void;
}
fn xxx(bpp: i32) -> ptr c_ulonglong {
    var tab: ptr c_ulonglong = null;
    match (bpp) {
        8 => { tab = (&cfb_tab8_be[0]) as ptr c_ulonglong; }
        16 => { tab = (&cfb_tab16_be[0]) as ptr c_ulonglong; }
        32 => { tab = (&cfb_tab32[0]) as ptr c_ulonglong; }
        default => { tab = (&cfb_tab32[0]) as ptr c_ulonglong; }
    }
    return tab;
}
fn main() -> i32 {
    var a: ptr c_ulonglong = xxx(8);
    unsafe {
        var b: c_ulonglong = a[0];
        if (b != cfb_tab8_be[0]) {
            abort();
        }
    }
    return 0;
}
