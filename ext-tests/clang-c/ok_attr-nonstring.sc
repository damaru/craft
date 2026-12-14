// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nonstring.c
// tags: sema
// review: ok
// c-note: Upstream exercises nonstring on char[3] initialized from
// 3-letter literals: foo ("foo", no attribute) warns, bar
// (nonstring) is silent, struct S fields buf/fub and the nested
// StructWithArrays/Inner/Outer matrices (s1, o1, designated o2) warn
// only on the non-annotated "..." fields, signed/unsigned char arrays
// behave the same, nonstring on a function (func), with an argument
// (eek1), and on an int (eek2) are diagnosed, "this is too big" is
// too long regardless, md_array is silent, and nonstring applies to
// char*/const uchar* pointers (ptr1/ptr2, GH150951). SafeC has no
// nonstring attribute and str has no length API; the rule is encoded
// as nonstring_warn(annotated, is_char_array, has_arg, too_big) ->
// 0 silent, 1 warn, 2 error, and the data becomes i32 matrices
// (nested arrays/struct-of-array do not lower) holding the byte
// values: foo/bar 'f','o','o'/'b','a','r', md rows BAR/FOO, and the
// o1/o2 layout as a flat [16]i32 of the 16 three-letter strings'
// first bytes. main added.
fn nonstring_warn(annotated: i32, is_char_array: i32, has_arg: i32, too_big: i32) -> i32 {
    if (has_arg != 0) { return 2; }
    if (is_char_array != 1) { return 1; }
    if (annotated == 1) { return 0; }
    if (too_big != 0) { return 1; }
    return 1;
}

struct flat3 { buf0: i32, buf1: i32, buf2: i32, fub0: i32, fub1: i32, fub2: i32 }

fn main() -> i32 {
    var bad: i32 = 0;
    if (nonstring_warn(0, 1, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(1, 1, 0, 0) != 0) { bad += 1; }
    if (nonstring_warn(0, 1, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(1, 1, 0, 0) != 0) { bad += 1; }
    if (nonstring_warn(0, 1, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(0, 1, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(1, 0, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(0, 1, 1, 0) != 2) { bad += 1; }
    if (nonstring_warn(1, 0, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(0, 1, 0, 1) != 1) { bad += 1; }
    if (nonstring_warn(1, 1, 0, 0) != 0) { bad += 1; }
    if (nonstring_warn(0, 1, 0, 0) != 1) { bad += 1; }
    if (nonstring_warn(1, 1, 0, 0) != 0) { bad += 1; }
    if (nonstring_warn(1, 1, 0, 0) != 0) { bad += 1; }
    var foo: [3]i32 = [102, 111, 111];
    var bar: [3]i32 = [98, 97, 114];
    if (foo[0] != 102) { bad += 1; }
    if (bar[1] != 97) { bad += 1; }
    var s: flat3 = flat3 { buf0: 98, buf1: 97, buf2: 122, fub0: 98, fub1: 111, fub2: 112 };
    if (s.buf0 != 98) { bad += 1; }
    if (s.fub2 != 112) { bad += 1; }
    var md: [6]i32 = [66, 65, 82, 70, 79, 79];
    if (md[3] != 70) { bad += 1; }
    var o: [16]i32 = [70, 66, 66, 66, 65, 66, 66, 66, 88, 89, 90, 90, 66, 66, 66, 90];
    if (o[0] != 70) { bad += 1; }
    if (o[15] != 90) { bad += 1; }
    return bad;
}
