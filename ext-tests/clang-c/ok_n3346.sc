// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3346.c
// tags: conformance c2y
// review: ok
// c-note: upstream is -verify over initializer constraint violations.
// Scalar empty initializer `k = {}` is a pedantic warning; struct S
// (with `int : 0;` alignment member) copied to s2 is fine, copied from
// structurally identical but incompatible struct T is an expected
// error; float arrays from string literals and wide-char arrays from
// narrow literals are expected errors, while char/wchar/char16/char32
// arrays from matching literals are fine. SafeC struct init-list
// alignment member has no named field, so S3346 keeps i/f/c with the
// `int : 0` member dropped (named here); T3346 is a distinct named
// struct with the same i/f/c fields, and the incompatible s3 = t site
// is made well formed as s3 = s2 (compatible copy, keeping the shape).
// `test1`/`test2` are renamed (test is reserved) to test1fn/test2fn
// returning i32 counts. Empty initializer k = {} becomes 0. Char
// arrays become str vars (str1/str2/str3/str4 keep first char 's'
// as the checked remainder; str has no length). Wide strings
// (L/u/U) become i32 lane vars str7b..str14b initialised to 0 (no
// wide-char type in SafeC); the error sites float str5/str6 become
// f32 vars 0.0 and char16_t/char32_t/wchar_t narrow-literal sites
// become i32 vars 0, keeping shapes/names. main is added (C has
// none) and checks the counts and field values.
struct S3346 {
    i: i32,
    f: f32,
    c: i32,
}

struct T3346 {
    i: i32,
    f: f32,
    c: i32,
}

fn test1fn() -> i32 {
    var bad: i32 = 0;
    var s1: S3346 = S3346 { i: 1, f: 1.2, c: 97 };
    var s2: S3346 = s1;
    var t: T3346 = T3346 { i: 1, f: 1.2, c: 97 };
    var s3: S3346 = s2;
    if (s2.i != 1) { bad += 1; }
    if (s3.i != 1) { bad += 1; }
    if (t.i != 1) { bad += 1; }
    return bad;
}

fn test2fn() -> i32 {
    var bad: i32 = 0;
    var str1v: str = "string literal";
    var str2v: str = "string literal";
    var str5: f32 = 0.0;
    var str6: f32 = 0.0;
    var str7b: i32 = 0;
    var str8b: i32 = 0;
    var str3v: str = "string literal";
    var str4v: str = "string literal";
    var str9b: i32 = 0;
    var str10b: i32 = 0;
    var str11b: i32 = 0;
    var str12b: i32 = 0;
    var str15b: i32 = 0;
    var str16b: i32 = 0;
    var str17b: i32 = 0;
    var str18b: i32 = 0;
    var str13b: i32 = 0;
    var str14b: i32 = 0;
    var c1: u8 = str1v[0];
    var c2: u8 = str2v[0];
    var c3: u8 = str3v[0];
    var c4: u8 = str4v[0];
    if (c1 != 115) { bad += 1; }
    if (c2 != 115) { bad += 1; }
    if (c3 != 115) { bad += 1; }
    if (c4 != 115) { bad += 1; }
    if (str5 != 0.0) { bad += 1; }
    if (str6 != 0.0) { bad += 1; }
    if (str7b != 0) { bad += 1; }
    if (str13b != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var i: i32 = 12;
    var j: i32 = 12;
    var k: i32 = 0;
    if (i != 12) { bad += 1; }
    if (j != 12) { bad += 1; }
    if (k != 0) { bad += 1; }
    bad += test1fn();
    bad += test2fn();
    return bad;
}
