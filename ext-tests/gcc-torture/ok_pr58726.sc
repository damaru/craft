// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58726.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the anonymous union becomes union uu with a plain i32
// c-note: f2 field; reading the 1-bit signed bit-field f2 is
// c-note: rewritten as a masked extraction of f1 (low bit set
// c-note: gives -1, else 0). sizeof(short)/sizeof(int) keep their
// c-note: type forms. __builtin_abort is abort. Union field and
// c-note: var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
union uu { f1: i32, f2: i32 }
var b: uu = uu { f1: 0 };
var a: i32 = 0;
var c: i32 = 0;
fn foo(p: c_short) -> c_short {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    return if (p < (0 as c_short)) { p } else { (av as c_short) };
}
fn main() -> i32 {
    if (sizeof(c_short) * (8 as usize) != (16 as usize) || sizeof(i32) * (8 as usize) != (32 as usize)) {
        return 0;
    }
    unsafe {
        b.f1 = 56374;
        var bitv: i32 = b.f1 & 1;
        var e: i32 = if (bitv != 0) { -1 } else { 0 };
        var dd: c_ushort = if (e == 0) { (b.f1 as c_ushort) } else { (0 as c_ushort) };
        c = foo(dd as c_short) as i32;
        if (c != ((56374 as i32) as c_short) as i32) {
            abort();
        }
        return 0;
    }
}
