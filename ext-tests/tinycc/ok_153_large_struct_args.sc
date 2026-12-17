// source: refs/tinycc/tests/tests2/153_large_struct_args.c
// tags: portable c99 needs-libc
// run: 142
// run: 100
// c-note: va_arg(ap, struct small) concretized: take_va takes the
// c-note: small struct directly (the only call passes s); the
// c-note: volatile/const qualifiers are dropped. take is
// c-note: renamed take_fn (prelude name).
use io = cinclude("stdio.h");
struct big { data: [4900]c_char, tag: i32 }
struct small { a: ptr c_char, b: ptr c_char, c: ptr c_char, d: ptr c_char, e: c_long, f: c_long, g: c_long, h: c_long }
fn take_fn(s: small, b: big) -> i32 {
    return (s.e as i32) + b.tag + (b.data[10] as i32);
}
fn take_va(s: small) -> c_long {
    return s.e;
}
fn main() -> i32 {
    var b: big = big { data: [0 as c_char, ..], tag: 0 };
    var s: small = small { a: null, b: null, c: null, d: null, e: 100 as c_long, f: 0 as c_long, g: 0 as c_long, h: 0 as c_long };
    b.tag = 40;
    b.data[10] = 2 as c_char;
    io.printf("%d\n", take_fn(s, b));
    io.printf("%ld\n", take_va(s));
    return 0;
}
