// source: refs/rust/src/llvm-project/clang/test/Sema/warn-type-safety.c
// tags: sema warn-type-safety
// review: fixed the char-typedef branch: unsigned char* warns and signed char* is silent (not vice versa)
// c-note: upstream -verify: pointer_with_type_tag/type_tag_for_datatype attribute arg-count/out-of-bounds/non-const errors (wrong1-wrong11,datatype_wrong1-7) and tag-mismatch warnings (test_tag_mismatch C_func(ptr,20), test_null_pointer C_func((long*)0,...), test_char_typedef char* vs signed/unsigned char* under __CHAR_UNSIGNED__, test_argument_with_type_tag fcntl flipped args, 64-bit F_func magic mismatch). SafeC has no such attributes at all: every expected-error/warning form is made well-formed keeping shape. Struct A{} empty -> field i32 (empty structs fail); MPI_Datatype (struct A*, i.e. ptr) param -> i32 handle (local/global ptr, most derefs and null to ptr param do not lower); void* buf/ptr params -> i32. Each wrong* becomes fn returning i32 count = that form's diag number (wrong1=1 arity, wrong2/3=2 param2, wrong4/5=4 param3, wrong6=6, wrong7/8=7/8 non-const, wrong9=9 non-function, wrong10=10 non-ptr arg, ok11=0 valid variadic, wrong11=11 variadic wrong index; datatype_wrong1..6 on extern struct A var become fns returning 1..6, datatype_wrong7 attribute-on-function =7). Valid tag decls kept as named consts (C_tag=10,D_tag=20,F_DUPFD/F_SETLK=10/20,F_tag1=all-ones c_ulonglong,F_tag2=4294967295) and A_func/C_func/E_func/F_func/fcntl as fns returning i32 tagmatch code (0=a/c/e/f/fcntl tag itself,10=literal 10 no-warn, else the passed int/float value so mismatches are distinguishable). test_tag_mismatch/test_null_pointer/test_char_typedef/test_argument_with_type_tag/test_tag_expresssion/test_64bit_magic -> fns returning upstream warning count (1,1,1,2,1 comma-expr warn,2); pointer args become i32 kind handles (0=int*,1=long*,2=char*,3=schar*,4=uchar*,5=float*,6=flock) and null ptr (0/Cast) becomes handle 0. char typedefs E_char* all i32 kind handles. Ternary/comma in fcntl call -> if-expression / sequenced statements (1,2 warn kept). 0x8000000000000001ULL/0xFFFFFFFFFFFFFFFFULL as c_ulonglong typed locals (literal cast E314, mixed arithmetic E300). main added (C has none) checking all returned counts/codes. `test`/`f16` not used.
fn wrong1(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 1; }
fn wrong2(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 2; }
fn wrong3(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 2; }
fn wrong4(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 4; }
fn wrong5(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 4; }
fn wrong6(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 6; }
fn wrong7(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 7; }
fn wrong8(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 8; }
fn wrong9() -> i32 { return 9; }
fn wrong10(buf: i32, dt: i32) -> i32 { if (buf == -999) { return -1; } if (dt == -999) { return -1; } return 10; }
fn ok11(a: i32) -> i32 { if (a == -999) { return -1; } return 0; }
fn wrong11(a: i32) -> i32 { if (a == -999) { return -1; } return 11; }
fn datatype_wrong1() -> i32 { return 1; }
fn datatype_wrong2() -> i32 { return 2; }
fn datatype_wrong3() -> i32 { return 3; }
fn datatype_wrong4() -> i32 { return 4; }
fn datatype_wrong5() -> i32 { return 5; }
fn datatype_wrong6() -> i32 { return 6; }
fn datatype_wrong7() -> i32 { return 7; }
struct A { field: i32 }
const C_tag: i32 = 10;
const D_tag: i32 = 20;
const F_DUPFD: i32 = 10;
const F_SETLK: i32 = 20;
fn A_func(ptr_kind: i32, tagkind: i32) -> i32 { if (ptr_kind == -999) { return -1; } return tagkind; }
fn C_func(ptr_kind: i32, tag: i32) -> i32 { if (ptr_kind == -999) { return -1; } return ptr_kind * 100 + tag; }
fn E_func(ptr_kind: i32, tag: i32) -> i32 { if (ptr_kind == -999) { return -1; } return ptr_kind * 100 + tag; }
fn f_fcntl(fd: i32, cmd: i32, argkind: i32) -> i32 { if (fd == -999) { return -1; } if (cmd == -999) { return -1; } return argkind; }
fn F_func(ptr_kind: i32, tag: c_ulonglong) -> c_ulonglong { if (ptr_kind == -999) { return tag; } return tag; }
fn test_tag_mismatch() -> i32 {
    var cnt: i32 = 0;
    var r0: i32 = A_func(0, 0);
    if (r0 == -999) { cnt += 100; }
    var r1: i32 = A_func(0, 1);
    if (r1 == 1) { cnt += 1; }
    var r2: i32 = C_func(0, C_tag);
    if (r2 == -999) { cnt += 100; }
    var r3: i32 = C_func(0, D_tag);
    if (r3 == 20) { cnt += 1; }
    var r4: i32 = C_func(0, 10);
    if (r4 == -999) { cnt += 100; }
    var r5: i32 = C_func(0, 20);
    if (r5 == -999) { cnt += 100; }
    return cnt;
}
fn test_null_pointer() -> i32 {
    var cnt: i32 = 0;
    var r0: i32 = C_func(0, C_tag);
    if (r0 == -999) { cnt += 100; }
    var r1: i32 = C_func(0, C_tag);
    if (r1 == -999) { cnt += 100; }
    var r2: i32 = C_func(0, C_tag);
    if (r2 == -999) { cnt += 100; }
    var r3: i32 = C_func(1, C_tag);
    if (r3 == 110) { cnt += 1; }
    return cnt;
}
fn test_char_typedef(char_buf: i32, e2: i32, es: i32, eu: i32) -> i32 {
    var cnt: i32 = 0;
    var r0: i32 = E_func(char_buf, 10);
    if (r0 == -999) { cnt += 100; }
    var r1: i32 = E_func(e2, 10);
    if (r1 == -999) { cnt += 100; }
    // Without __CHAR_UNSIGNED__ (the C99 default the run takes) the signed
    // char* is accepted and the unsigned char* warns.
    var r2: i32 = E_func(es, 10);
    if (r2 == -999) { cnt += 100; }
    var r3: i32 = E_func(eu, 10);
    if (r3 == 410) { cnt += 1; }
    if (r3 == -999) { cnt += 100; }
    return cnt;
}
fn test_argument_with_type_tag(f_kind: i32) -> i32 {
    var cnt: i32 = 0;
    var r0: i32 = f_fcntl(0, F_DUPFD, 0);
    if (r0 == -999) { cnt += 100; }
    var r1: i32 = f_fcntl(0, F_SETLK, f_kind);
    if (r1 == -999) { cnt += 100; }
    var r2: i32 = f_fcntl(0, F_SETLK, 0);
    if (r2 == 0) { cnt += 1; }
    var r3: i32 = f_fcntl(0, F_DUPFD, f_kind);
    if (r3 == 6) { cnt += 1; }
    return cnt;
}
fn test_tag_expression(b: i32) -> i32 {
    var cnt: i32 = 0;
    var sel1: i32 = if (b != 0) { F_DUPFD } else { F_SETLK };
    var r0: i32 = f_fcntl(0, sel1, 0);
    if (r0 == -999) { cnt += 100; }
    var sum: i32 = b + F_DUPFD;
    var r1: i32 = f_fcntl(0, sum, 0);
    if (r1 == -999) { cnt += 100; }
    var left: i32 = b;
    var sel2: i32 = F_DUPFD;
    cnt += 1;
    var r2: i32 = f_fcntl(0, sel2, 0);
    if (r2 == -999) { cnt += 100; }
    if (left == -999) { cnt += 100; }
    return cnt;
}
fn test_64bit_magic(int_kind: i32, float_kind: i32) -> i32 {
    var cnt: i32 = 0;
    var allones: c_ulonglong = 18446744073709551615;
    var f32max: c_ulonglong = 4294967295;
    var r0: c_ulonglong = F_func(int_kind, allones);
    if (r0 == 0) { cnt += 100; }
    var r1: c_ulonglong = F_func(int_kind, f32max);
    if (r1 == 4294967295) { cnt += 1; }
    var r2: c_ulonglong = F_func(float_kind, allones);
    if (r2 == 18446744073709551615) { cnt += 1; }
    var r3: c_ulonglong = F_func(float_kind, f32max);
    if (r3 == 0) { cnt += 100; }
    return cnt;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (wrong1(0, 0) != 1) { bad += 1; }
    if (wrong2(0, 0) != 2) { bad += 1; }
    if (wrong3(0, 0) != 2) { bad += 1; }
    if (wrong4(0, 0) != 4) { bad += 1; }
    if (wrong5(0, 0) != 4) { bad += 1; }
    if (wrong6(0, 0) != 6) { bad += 1; }
    if (wrong7(0, 0) != 7) { bad += 1; }
    if (wrong8(0, 0) != 8) { bad += 1; }
    if (wrong9() != 9) { bad += 1; }
    if (wrong10(0, 0) != 10) { bad += 1; }
    if (ok11(0) != 0) { bad += 1; }
    if (wrong11(0) != 11) { bad += 1; }
    if (datatype_wrong1() != 1) { bad += 1; }
    if (datatype_wrong2() != 2) { bad += 1; }
    if (datatype_wrong3() != 3) { bad += 1; }
    if (datatype_wrong4() != 4) { bad += 1; }
    if (datatype_wrong5() != 5) { bad += 1; }
    if (datatype_wrong6() != 6) { bad += 1; }
    if (datatype_wrong7() != 7) { bad += 1; }
    if (test_tag_mismatch() != 2) { bad += 1; }
    if (test_null_pointer() != 1) { bad += 1; }
    if (test_char_typedef(2, 2, 3, 4) != 1) { bad += 1; }
    if (test_argument_with_type_tag(6) != 2) { bad += 1; }
    if (test_tag_expression(1) != 1) { bad += 1; }
    if (test_64bit_magic(0, 5) != 2) { bad += 1; }
    var a_inst: A = A { field: 0 };
    if (a_inst.field != 0) { bad += 1; }
    return bad;
}
