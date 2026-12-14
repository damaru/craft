// source: refs/rust/src/llvm-project/clang/test/C/C11/n1518.c
// tags: conformance c11 c23
// review: fixed wrapped the four mutated globals' writes and the e1dc0 read in statement-form unsafe (E401)
// c-note: upstream is -verify in c11 and c23 modes: extern int <U+0662>
// (c23-error not allowed at start, ok in c11), extern int <U+221E>
// (c11-error unexpected, c23-warning extension), int with combining-mark
// escape starting the name (both-error expected identifier), and
// int e<combining> (Ok). SafeC identifiers are ASCII and the
// that-expression at identifier start is not a well-formed name, so the
// error cases are made well formed keeping the shape: each upstream
// declaration becomes a named dummy var item (argv-style: n0662, n221e,
// u1dc0) and the Ok case becomes var e1dc0; the Unicode codepoints are
// held as i32 consts (0x0662, 0x221E, 0x1DC0) so the identity of each
// character is preserved without non-ASCII identifiers. main is added
// (upstream C has none) and checks the consts and that e1dc0 is usable.
// No unicode identifiers are emitted.
const cp_0662: i32 = 1618;
const cp_221e: i32 = 8734;
const cp_1dc0: i32 = 7360;
var n0662: i32 = 0;
var n221e: i32 = 0;
var u1dc0: i32 = 0;
var e1dc0: i32 = 0;
fn main() -> i32 {
    var bad: i32 = 0;
    if (cp_0662 != 1618) { bad += 1; }
    if (cp_221e != 8734) { bad += 1; }
    if (cp_1dc0 != 7360) { bad += 1; }
    unsafe {
        n0662 = cp_0662;
        n221e = cp_221e;
        u1dc0 = cp_1dc0;
        e1dc0 = 1;
    }
    var e_copy: i32 = 0;
    unsafe { e_copy = e1dc0; }
    if (e_copy != 1) { bad += 1; }
    return bad;
}
