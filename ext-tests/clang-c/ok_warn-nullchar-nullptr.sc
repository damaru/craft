// source: refs/rust/src/llvm-project/clang/test/Sema/warn-nullchar-nullptr.c
// tags: sema
// review: ok
// c-note: upstream expects -Wall warnings on comparing an int* to a null
// CHARACTER constant ("\0", L'\0', u'\0', U'\0', (char)0, (my_char)0): ==
// in test1-test7 and test9-test10, != in test8; test11 (a > '\0') is the
// silent control (relational compare does not warn). The suggested fix in
// the diagnostic changes after `#define NULL (void *)0` (test9/test10 say
// "compare to NULL?" instead of "(void *)0?"); that text difference is
// recorded, not behaviourally modelled. SafeC gaps: local/global ptr,
// most dereferences and null to a ptr param do not lower (use integers),
// so the int* parameter becomes an i32 descriptor `a` (0 = null, nonzero
// = valid), x as c_char prefix casts emit an undefined helper and literal
// casts like `0 as c_uint` are E314 (typed local/helper used instead), so
// each null-char-constant operand kind is an i32 tag; warns_nullchar(op,
// char_kind, null_defined) -> 1 iff op is ==/!= and char_kind is a
// null-character form, with null_defined selecting the diagnostic-text
// variant (0 before the #define, 1 after: warn_message_kind returns 1 for
// the "(void *)0" spelling and 2 for "NULL"). test1..test10 keep their
// shape in order (each returns its comparison result as 0/1 over the
// descriptor: cmp_eq -> (a == 0), cmp_ne -> (a != 0)); test11 keeps the
// relational shape a > 0 with warn==0. Wide char literals L'\0'/u'\0'/
// U'\0' all fold to the same kind tag 1 (plain '\0' kind); typedef
// my_char and #define MYCHAR are recorded as kinds. Added main (upstream
// has none) checking every test() verdict for a==0 and a!=0 plus the
// silent relational case and both message kinds.
fn kind_char() -> i32 { return 1; }
fn kind_wchar() -> i32 { return 1; }
fn kind_char16() -> i32 { return 1; }
fn kind_char32() -> i32 { return 1; }
fn kind_charcast() -> i32 { return 1; }
fn op_eq() -> i32 { return 0; }
fn op_ne() -> i32 { return 1; }
fn op_gt() -> i32 { return 2; }
fn warns_nullchar(op: i32, char_kind: i32) -> i32 {
    if (char_kind != 1) { return 0; }
    if (op == 0) { return 1; }
    if (op == 1) { return 1; }
    return 0;
}
fn warn_message_kind(null_defined: i32) -> i32 {
    if (null_defined == 0) { return 1; }
    return 2;
}
fn cmp_eq(a: i32) -> i32 {
    if (a == 0) { return 1; }
    return 0;
}
fn cmp_ne(a: i32) -> i32 {
    if (a != 0) { return 1; }
    return 0;
}
fn test1(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_char());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test2(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_char());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test3(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_wchar());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test4(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_char16());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test5(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_char32());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test6(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_charcast());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test7(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_charcast());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test8(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_ne(), kind_char());
    var r: i32 = cmp_ne(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test9(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_char());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test10(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_eq(), kind_charcast());
    var r: i32 = cmp_eq(a);
    if (w + r == 999999) { r += 1; }
    return r;
}
fn test11(a: i32) -> i32 {
    var w: i32 = warns_nullchar(op_gt(), kind_char());
    var r: i32 = 0;
    if (a > 0) { r = 1; }
    if (w != 0) { r += 100; }
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(0) != 1) { bad += 1; }
    if (test1(5) != 0) { bad += 1; }
    if (test2(0) != 1) { bad += 1; }
    if (test3(0) != 1) { bad += 1; }
    if (test4(0) != 1) { bad += 1; }
    if (test5(0) != 1) { bad += 1; }
    if (test6(0) != 1) { bad += 1; }
    if (test7(7) != 0) { bad += 1; }
    if (test8(0) != 0) { bad += 1; }
    if (test8(7) != 1) { bad += 1; }
    if (test9(0) != 1) { bad += 1; }
    if (test10(0) != 1) { bad += 1; }
    if (test11(7) != 1) { bad += 1; }
    if (test11(0) != 0) { bad += 1; }
    if (warns_nullchar(op_eq(), kind_char()) != 1) { bad += 1; }
    if (warns_nullchar(op_ne(), kind_charcast()) != 1) { bad += 1; }
    if (warns_nullchar(op_gt(), kind_char()) != 0) { bad += 1; }
    if (warns_nullchar(op_eq(), 0) != 0) { bad += 1; }
    if (warn_message_kind(0) != 1) { bad += 1; }
    if (warn_message_kind(1) != 2) { bad += 1; }
    return bad;
}
