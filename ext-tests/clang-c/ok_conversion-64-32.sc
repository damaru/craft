// source: refs/rust/src/llvm-project/clang/test/Sema/conversion-64-32.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -Wshorten-64-to-32 on x86_64:
// test0 (return long as int) and test2 (return long/2) warn, test1's vector
// conversion long2->int4 and test3 (char test3(short){return s*2;}) do not.
// SafeC forbids implicit conversions (literal `as` casts are E314, so
// c_long/c_short values are typed locals/helpers first), so each function
// keeps its shape with explicit casts: long -> c_long param, `as i32` on
// the return value; test1 vector_size types become i32 scalars
// (vector_size has no SafeC form; int4 v127 = a becomes v127 = a);
// test3 short -> c_short param, s*2 computed in i32, return i32 because
// `x as c_char` emits an undefined helper. The warned/no-warning
// distinction has no SafeC equivalent and is dropped. main added (none).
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
