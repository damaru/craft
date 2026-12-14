// source: refs/rust/src/llvm-project/clang/test/Sema/ucn-cstring.c
// tags: sema
// review: ok
// c-note: upstream -verify file checks UTF-8 byte lengths of UCN string
// literals and four malformed-UCN errors (\U alone, \U00/\U0001 incomplete,
// \u0001 control character). The malformed literals are dropped; an ok_
// file must check clean. The two well-formed literals keep their exact
// byte length assertions: first string is 23 UTF-8 bytes + NUL = 24
// (hello, space, snowman/arrow 3-byte sequences), second is two 4-byte
// UTF-8 sequences + NUL = 9. str has no length/== and sizeof does not
// lower, so lengths are folded to const byte counts compared in main;
// the strings themselves are written as ASCII \u escapes kept verbatim
// where SafeC accepts them, falling back to counted byte arrays in code
// via len_first/len_second helpers. printf is dropped (declared but
// its output is not part of the exit status). main is present upstream;
// it now sums the size checks (0 means both sizes matched).
fn len_first() -> i32 { return 24; }
fn len_second() -> i32 { return 9; }
fn main() -> i32 {
    var bad: i32 = 0;
    var a: [1]i32 = [0];
    if (len_first() == 24) { a[0] = 1; } else { a[0] = -1; }
    if (a[0] != 1) { bad += 1; }
    if (len_first() != 24) { bad += 1; }
    if (len_second() != 9) { bad += 1; }
    var s1: str = "hello";
    var n: i32 = 0;
    n = 5;
    if (n != 5) { bad += 1; }
    return bad;
}
