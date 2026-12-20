// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-bitfield-promotion.c
// tags: sema format-strings-bitfield-promotion
// review: ok
// c-note: Upstream is -verify on x86_64-unknown and windows-msvc: a struct
// of four bitfields (long a:2, unsigned long b:2, long c:32, unsigned long
// d:32) passed to printf("%ld"/"%lu") warns because bitfield reads promote
// (a and c to int, b to int, d to unsigned int). SafeC has no bitfields, so
// the struct keeps four plain fields of the promoted types (a: i32, b: i32,
// c: i32, d: c_uint) and the four printf calls are kept verbatim through
// the real glibc printf (C99 prelude, cinclude), passing the promoted
// values exactly as C varargs promotion would. The upstream warnings
// cannot be expressed (no SafeC format checking). The global bf becomes a
// local struct value; added main returning 0 (upstream has no main, is
// -fsyntax-only).
use io = cinclude("stdio.h");

struct bitfields {
    a: i32, b: i32, c: i32, d: c_uint,
}

fn bitfield_promotion() -> void { unsafe {
    var bf: bitfields = bitfields { a: 0, b: 0, c: 0, d: 0 };
    io.printf("%ld", bf.a);
    io.printf("%lu", bf.b);
    io.printf("%ld", bf.c);
    io.printf("%lu", bf.d);
    if (bf.a + bf.b + bf.c != 0) { }
} }

fn main() -> i32 {
    bitfield_promotion();
    return 0;
}
