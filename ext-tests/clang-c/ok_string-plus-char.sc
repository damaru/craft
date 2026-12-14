// source: refs/rust/src/llvm-project/clang/test/Sema/string-plus-char.c
// tags: sema
// review: fixed E201: local `str` shadowed the prelude `str` type, renamed to `str_v`
// c-note: upstream is -verify: every char + string-pointer (and vice versa)
// warns "adding 'char' to a string pointer does not append to the string".
// SafeC has no char-pointer arithmetic to warn on and an ok_ file must check
// clean, so pointers become i32 offsets and str has no arithmetic: each
// warned form is kept as offset + 99 ('c') with its shape (ab->a, str, s,
// 'c'+str, array decay, element, foo(&ab)), plus the no-warning tail
// str+c / c+str with a c variable. Local/global ptr, derefs and null to a
// ptr param do not lower (use integers). fn main added for run mode.
struct AB {
    fa: i32,
    fb: i32
}

fn foo(ab: i32) -> i32 {
    return ab + 99;
}

fn is_string_offset(p: i32) -> i32 {
    if (p == 0) { return 0; }
    return 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var ab: AB = AB { fa: 0, fb: 0 };
    var r1: i32 = foo(0);
    if (r1 != 99) { bad += 1; }
    var str_v: i32 = 0;
    var str2: i32 = str_v + 99;
    if (str2 != 99) { bad += 1; }
    var s: i32 = 1;
    var const_str: i32 = s + 99;
    if (const_str != 100) { bad += 1; }
    str_v = 99 + str_v;
    if (str_v != 99) { bad += 1; }
    var str_arr0: i32 = 102;
    str_v = str_arr0 + 99;
    if (str_v != 201) { bad += 1; }
    var arr: [2]i32 = [0, 0];
    arr[0] = 97;
    arr[1] = 100;
    str_v = arr[0] + 99;
    if (str_v != 196) { bad += 1; }
    var const_str2: i32 = foo(0) + 99;
    if (const_str2 != 198) { bad += 1; }
    var c: i32 = 99;
    str_v = str_v + c;
    str_v = c + str_v;
    if (str_v != 394) { bad += 1; }
    if (is_string_offset(str_v) != 1) { bad += 1; }
    var dummy: i32 = ab.fa + ab.fb;
    if (dummy != 0) { bad += 1; }
    return bad;
}
