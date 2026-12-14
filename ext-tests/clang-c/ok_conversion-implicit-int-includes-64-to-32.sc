// source: refs/rust/src/llvm-project/clang/test/Sema/conversion-implicit-int-includes-64-to-32.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -Wimplicit-int-conversion on
// x86_64: same body as conversion-64-32.c (test0/test1/test2/test3) but
// -Wshorten-64-to-32 is replaced by -Wimplicit-int-conversion, which adds
// one more warning: test3's `char test3(short s){ return s*2; }` now warns
// 'int' to 'char' (in conversion-64-32.c test3 had no warning). SafeC
// forbids implicit conversions (literal `as` casts are E314, so
// c_long/c_short values are typed locals/helpers first), so each function
// keeps its shape with explicit casts: long -> c_long param, `as i32` on
// returns; vector_size types -> i32 scalars (no SafeC form); test3 short
// -> c_short, s*2 in i32, return i32 because `x as c_char` emits an
// undefined helper. The warned/no-warning distinction (the whole point of
// the upstream flag swap) has no SafeC equivalent and is dropped; the
// well-formed explicit-cast forms are kept. main added (none upstream).
fn test0(v: c_long) -> i32 { return v as i32; }

fn test1(a: i32) -> i32 {
    var v127: i32 = a;
    return v127;
}

fn test2(v: c_long) -> i32 {
    var two: c_long = 2;
    var half: c_long = v / two;
    return half as i32;
}

fn test3(s: c_short) -> i32 {
    var r: i32 = s as i32 * 2;
    return r as i32;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var five_l: c_long = 5;
    var ten_l: c_long = 10;
    var three_s: c_short = 3;
    if (test0(five_l) != 5) { bad += 1; }
    if (test1(7) != 7) { bad += 1; }
    if (test2(ten_l) != 5) { bad += 1; }
    if (test3(three_s) != 6) { bad += 1; }
    return bad;
}
