// source: refs/rust/src/llvm-project/clang/test/Sema/count-builtins.c
// tags: sema c23
// review: ok
// c-note: upstream is -verify: __builtin_popcountg/clzg/ctzg called with
// 0 or too many arguments and with short/int/__int128/_BitInt(128)/double/
// vector-of-2 arguments (all expected errors: 1st arg must be a scalar
// unsigned integer, 2nd arg of clz/ctz must be scalar int). SafeC has no
// __int128/_BitInt/ext_vector types and no such builtins, so each argument
// is an i32 type-kind descriptor (0 short, 1 int, 2 __int128, 3 _BitInt,
// 4 double, 5 vector2, 6 unsigned int) and stub helpers encode clang's
// rules: uscalar(k)=1 iff k==6, is_int(k)=1 iff k==1. The three test_*
// functions keep their parameter lists as kind descriptors and return how
// many of their upstream calls would be accepted (0 for every upstream
// call: popcountg rejects all six kinds, clzg/ctzg additionally reject
// unsigned as the 2nd argument). main is added (C test has none) and also
// checks the positive controls uscalar(6)==1 and is_int(1)==1.
fn uscalar(k: i32) -> i32 {
    if (k == 6) { return 1; }
    return 0;
}

fn is_int(k: i32) -> i32 {
    if (k == 1) { return 1; }
    return 0;
}

fn popcountg(k: i32) -> i32 {
    return uscalar(k);
}

fn clzg(k: i32, k2: i32) -> i32 {
    if (uscalar(k) == 0) { return 0; }
    return is_int(k2);
}

fn ctzg(k: i32, k2: i32) -> i32 {
    if (uscalar(k) == 0) { return 0; }
    return is_int(k2);
}

fn test_builtin_popcountg(s: i32, i: i32, i128: i32, bi128: i32, d: i32, i2: i32) -> i32 {
    var n: i32 = 0;
    n += popcountg(s);
    n += popcountg(i);
    n += popcountg(i128);
    n += popcountg(bi128);
    n += popcountg(d);
    n += popcountg(i2);
    return n;
}

fn test_builtin_clzg(s: i32, i: i32, ui: i32, i128: i32, bi128: i32, d: i32, i2: i32) -> i32 {
    var n: i32 = 0;
    n += clzg(s, i);
    n += clzg(i, i);
    n += clzg(i128, i);
    n += clzg(bi128, i);
    n += clzg(d, i);
    n += clzg(i2, i);
    n += clzg(i2, i);
    n += clzg(ui, ui);
    n += clzg(ui, i128);
    n += clzg(ui, bi128);
    n += clzg(ui, d);
    n += clzg(ui, i2);
    return n;
}

fn test_builtin_ctzg(s: i32, i: i32, ui: i32, i128: i32, bi128: i32, d: i32, i2: i32) -> i32 {
    var n: i32 = 0;
    n += ctzg(s, i);
    n += ctzg(i, i);
    n += ctzg(i128, i);
    n += ctzg(bi128, i);
    n += ctzg(d, i);
    n += ctzg(i2, i);
    n += ctzg(i2, i);
    n += ctzg(ui, ui);
    n += ctzg(ui, i128);
    n += ctzg(ui, bi128);
    n += ctzg(ui, d);
    n += ctzg(ui, i2);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_builtin_popcountg(0, 1, 2, 3, 4, 5) != 0) { bad += 1; }
    if (test_builtin_clzg(0, 1, 6, 2, 3, 4, 5) != 0) { bad += 1; }
    if (test_builtin_ctzg(0, 1, 6, 2, 3, 4, 5) != 0) { bad += 1; }
    if (popcountg(6) != 1) { bad += 1; }
    if (clzg(6, 1) != 1) { bad += 1; }
    if (ctzg(6, 1) != 1) { bad += 1; }
    return bad;
}
