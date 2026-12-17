// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58984.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the bit-fields (8/5-bit in S, 5-bit in T, with unnamed
// c-note: padding fields) become plain i32/c_char fields; the
// c-note: only stored values are 1, which fit every field, so no
// c-note: masking is needed. The global pointer c starts null
// c-note: and is set in main inside unsafe (item-level borrowing
// c-note: of a var global is E401). __builtin_abort is abort.
// c-note: var globals and pointer derefs are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { f0: i32, f1: i32 }
struct T { f0: c_char, f1: i32 }
var a: i32 = 0;
var c: ptr i32 = null;
var e: i32 = 0;
var n: i32 = 0;
var b: i32 = 0;
var m: i32 = 0;
fn foo(p: S) -> i32 {
    unsafe {
        var ff: [36]ptr const c_ushort = [null, ..];
        while (e < 2) {
            var ip: ptr ptr const c_ushort = (&ff[0]) as ptr ptr const c_ushort;
            *c = *c ^ 1;
            if (p.f1 != 0) {
                *ip = null;
                return b;
            }
            e += 1;
        }
        return 0;
    }
}
fn bar(p: T) -> i32 {
    unsafe {
        var ff: [36]ptr const c_ushort = [null, ..];
        while (e < 2) {
            var ip: ptr ptr const c_ushort = (&ff[0]) as ptr ptr const c_ushort;
            *c = *c ^ 1;
            if (p.f1 != 0) {
                *ip = null;
                return b;
            }
            e += 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    unsafe {
        c = (&a) as ptr i32;
        var ov: S = S { f0: 1, f1: 1 };
        foo(ov);
        m = if ((n != 0) || (ov.f0 != 0)) { 1 } else { 0 };
        if (a != 1) {
            abort();
        }
        e = 0;
        var pv: T = T { f0: 1, f1: 1 };
        bar(pv);
        var mv: i32 = if ((n != 0) || ((pv.f0 as i32) != 0)) { 1 } else { 0 };
        m = m | mv;
        if (a != 0) {
            abort();
        }
        return 0;
    }
}
